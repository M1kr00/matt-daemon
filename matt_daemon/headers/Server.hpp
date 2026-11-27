#ifndef __SERVER_HPP__
#define __SERVER_HPP__

#include <string>
#include <array>

#include <sys/select.h>
#ifdef BONUS
#include <openssl/ssl.h>
#endif
#include <unordered_map>
#include <memory>

#include "Client.hpp"

#include <signal.h>
#include <atomic>

namespace MattDaemon
{
	class Server
	{
		#ifdef BONUS
			SSL_CTX *_ctx;
			SSL *HandleSSL(uint64_t socket);
			std::string	sha256(const std::string &password);

		public:
			void StartSSL();
		#endif
		private:
			void CloseDaemon();
			void CloseNC();
			bool CanCreate();
			void HandlePID(pid_t, std::string, std::string);
			void CreateLock();

			int _lockFD = -1;
			int _serverFD = -1;

			std::unordered_map<int, std::unique_ptr<Client> > _clients;

			fd_set _readfds;
			std::array<char, 1024> _buffer;

			bool HandleConnections();

			std::atomic<bool> _shutdownRequired = false;
			static std::atomic<Server *> _instance;
			
			static void HandleSignals(int);

		public:
			void StartDaemon();
			void StartSignalHandler();
			void StartNC();
			void Loop();

			Server();
			Server(const Server &) = delete;
			~Server();
			Server &operator=(const Server &) = delete;
	};

} // namespace MattDaemon

#endif // __SERVER_HPP__