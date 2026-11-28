// SPDX-License-Identifier: GPL-3.0-only
//
// VCMI's network layer on the AE350, in place of lib/network's
// NetworkHandler, NetworkConnection, NetworkServer and NetworkDiscovery,
// which are built on Boost.Asio's sockets.  The board has no network, and
// single-player needs none: the client and its in-process server talk over
// VCMI's InternalConnection, whose packets and VCMI's timers go through an
// event loop that each network thread runs.  The loop is a queue of handlers
// and a set of timers under a mutex and condition variable, so a thread
// running it with nothing to do waits on the cooperative scheduler
// (firmware/rt/pthread.c) and lets the others run.
//
// InternalConnection and the internal half of NetworkServer follow VCMI
// 1.7.5's lib/network/NetworkConnection.cpp and NetworkServer.cpp
// (GPL-2.0-or-later, authors listed in VCMI's AUTHORS); TCP, remote
// connections and LAN discovery report that they are unavailable.
#include "StdInc.h"
#include "network/NetworkInterface.h"
#include "network/NetworkDiscovery.h"

#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>

VCMI_LIB_NAMESPACE_BEGIN

/// The event loop: what boost::asio::io_context is to VCMI's network threads.
class NetworkContext
{
	using Clock = std::chrono::steady_clock;

	std::mutex mutex;
	std::condition_variable wake;
	std::deque<std::function<void()>> ready;
	std::multimap<Clock::time_point, std::function<void()>> timers;
	bool stopped = false;

public:
	void post(std::function<void()> handler)
	{
		{
			std::lock_guard lock(mutex);
			ready.push_back(std::move(handler));
		}
		wake.notify_all();
	}

	void postAfter(std::chrono::milliseconds delay, std::function<void()> handler)
	{
		{
			std::lock_guard lock(mutex);
			timers.emplace(Clock::now() + delay, std::move(handler));
		}
		wake.notify_all();
	}

	/// Runs handlers until stop(); a handler's exception leaves run() as it
	/// leaves io_context::run().
	void run()
	{
		std::unique_lock lock(mutex);
		while (!stopped)
		{
			auto now = Clock::now();
			while (!timers.empty() && timers.begin()->first <= now)
			{
				ready.push_back(std::move(timers.begin()->second));
				timers.erase(timers.begin());
			}
			if (ready.empty())
			{
				if (timers.empty())
					wake.wait(lock);
				else
					wake.wait_until(lock, timers.begin()->first);
				continue;
			}
			auto handler = std::move(ready.front());
			ready.pop_front();
			lock.unlock();
			handler();
			lock.lock();
		}
	}

	void stop()
	{
		{
			std::lock_guard lock(mutex);
			stopped = true;
		}
		wake.notify_all();
	}
};

namespace
{

class InternalConnection final : public IInternalConnection, public std::enable_shared_from_this<InternalConnection>
{
	std::weak_ptr<IInternalConnection> otherSideWeak;
	NetworkContext & context;
	INetworkConnectionListener & listener;
	bool connectionActive = false;

public:
	InternalConnection(INetworkConnectionListener & listener, NetworkContext & context)
		: context(context)
		, listener(listener)
	{
	}

	void receivePacket(const std::vector<std::byte> & message) override
	{
		context.post([self = shared_from_this(), message]() {
			if (self->connectionActive)
				self->listener.onPacketReceived(self, message);
		});
	}

	void disconnect() override
	{
		context.post([self = shared_from_this()]() {
			self->listener.onDisconnected(self, "Internal connection has been terminated");
			self->otherSideWeak.reset();
			self->connectionActive = false;
		});
	}

	void connectTo(std::shared_ptr<IInternalConnection> connection) override
	{
		otherSideWeak = connection;
		connectionActive = true;
	}

	void sendPacket(const std::vector<std::byte> & message) override
	{
		auto otherSide = otherSideWeak.lock();
		if (otherSide)
			otherSide->receivePacket(message);
	}

	void setAsyncWritesEnabled(bool on) override
	{
	}

	void close() override
	{
		auto otherSide = otherSideWeak.lock();
		if (otherSide)
			otherSide->disconnect();
		otherSideWeak.reset();
		connectionActive = false;
	}
};

class InternalServer final : public INetworkConnectionListener, public INetworkServer
{
	NetworkContext & context;
	std::set<std::shared_ptr<INetworkConnection>> connections;
	INetworkServerListener & listener;

	void onDisconnected(const std::shared_ptr<INetworkConnection> & connection, const std::string & errorMessage) override
	{
		logNetwork->info("Connection lost! Reason: %s", errorMessage);
		if (connections.count(connection))
		{
			connections.erase(connection);
			listener.onDisconnected(connection, errorMessage);
		}
	}

	void onPacketReceived(const std::shared_ptr<INetworkConnection> & connection, const std::vector<std::byte> & message) override
	{
		listener.onPacketReceived(connection, message);
	}

public:
	InternalServer(INetworkServerListener & listener, NetworkContext & context)
		: context(context)
		, listener(listener)
	{
	}

	uint16_t start(uint16_t port) override
	{
		throw std::runtime_error("TinyVCMI has no network: cannot listen on a port");
	}

	void receiveInternalConnection(std::shared_ptr<IInternalConnection> remoteConnection) override
	{
		auto localConnection = std::make_shared<InternalConnection>(*this, context);
		connections.insert(localConnection);
		localConnection->connectTo(remoteConnection);
		remoteConnection->connectTo(localConnection);
		listener.onNewConnection(localConnection);
	}
};

class NoDiscovery final : public IServerDiscovery
{
public:
	void start() override {}
	void abort() override {}
};

class NoDiscoveryListener final : public IServerDiscoveryListener
{
public:
	void start() override {}
	void stop() override {}
};

class TinyNetworkHandler final : public INetworkHandler
{
	NetworkContext context;

public:
	std::unique_ptr<INetworkServer> createServerTCP(INetworkServerListener & listener) override
	{
		return std::make_unique<InternalServer>(listener, context);
	}

	void connectToRemote(INetworkClientListener & listener, const std::string & host, uint16_t port) override
	{
		context.post([&listener]() { listener.onConnectionFailed("TinyVCMI has no network"); });
	}

	void createInternalConnection(INetworkClientListener & listener, INetworkServer & server) override
	{
		auto localConnection = std::make_shared<InternalConnection>(listener, context);
		server.receiveInternalConnection(localConnection);
		context.post([&listener, localConnection]() { listener.onConnectionEstablished(localConnection); });
	}

	std::shared_ptr<INetworkConnection> createAsyncConnection(INetworkConnectionListener & listener) override
	{
		auto loopbackConnection = std::make_shared<InternalConnection>(listener, context);
		loopbackConnection->connectTo(loopbackConnection);
		return loopbackConnection;
	}

	void createTimer(INetworkTimerListener & listener, std::chrono::milliseconds duration) override
	{
		context.postAfter(duration, [&listener]() { listener.onTimer(); });
	}

	std::shared_ptr<IServerDiscovery> createServerDiscovery(IServerDiscoveryObserver & listener) override
	{
		return std::make_shared<NoDiscovery>();
	}

	std::shared_ptr<IServerDiscoveryListener> createServerDiscoveryListener(IServerDiscoveryAnnouncer & announcer, uint16_t port) override
	{
		return std::make_shared<NoDiscoveryListener>();
	}

	void run() override { context.run(); }
	void stop() override { context.stop(); }
	NetworkContext & getContext() override { return context; }
};

} // namespace

std::unique_ptr<INetworkHandler> INetworkHandler::createHandler()
{
	return std::make_unique<TinyNetworkHandler>();
}

std::vector<std::string> ServerDiscovery::ipAddresses()
{
	return {};
}

VCMI_LIB_NAMESPACE_END
