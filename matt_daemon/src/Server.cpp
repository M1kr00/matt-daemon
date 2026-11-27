#include "Server.hpp"

#include "Defines.hpp"
#include <cstring>
#include <filesystem>

#include <iostream>
#include <unistd.h>

#include <fcntl.h>
#include <sys/file.h>

#include "Ext/LoggerLib/TintinReporter.hpp"
#include "Ext/LoggerLib/UtilityFunctions.hpp"

#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>

#ifdef BONUS
#include <algorithm>
#include <openssl/err.h>
#endif

namespace MattDaemon
{
	std::atomic<MattDaemon::Server *> MattDaemon::Server::_instance{nullptr};

	void Server::StartDaemon()
	{
		if (geteuid() != 0)
			throw std::runtime_error("- Matt_daemon: Root required!");
		if (this->CanCreate() == false)
			throw std::runtime_error("\033[1;37m[INFO] Socket already exist, closing current process.\033[0;m");
		LoggerLib::LogInfo("- Matt_daemon: Started.");
		pid_t pid;
		LoggerLib::LogInfo("- Matt_daemon: Creating server.");
		pid = fork();
		this->HandlePID(pid, "Failed the first fork.", "Parent process closed.");

		LoggerLib::LogInfo("- Matt_daemon: Server created.");

		if (setsid() < 0)
			throw std::runtime_error("\033[1;31m[ERROR] Failed the create the session ID.\033[0;m");

		pid = fork();
		HandlePID(pid, "Failed the second fork.", "Child process closed.");
		LoggerLib::LogInfo("- Matt_daemon: Entering Daemon mode.");

		if ((chdir("/")) < 0)
		{
			std::cerr << "hello\n";
			// LoggerLib::LogError("- Matt_daemon: Failed to chdir on /");
			throw std::runtime_error("- Matt_daemon: Failed to chdir on /");
		}
		umask(0);
		pclose(stdin);
		pclose(stdout);
		pclose(stderr);

		this->CreateLock();
		if (LoggerLib::Tintin_reporter::InitLogger(LoggerLib::LogLevel::INFO, Defines::LOG_PATH,
												   {true, true, false, true}) == false)
			throw std::runtime_error("\033[1;37m[ERROR] Failed to launch Tintin.\033[0;m");
	}

	void Server::StartSignalHandler()
	{
		Server::_instance.store(this);
		struct sigaction sa{};
		sa.sa_handler = Server::HandleSignals;
		sa.sa_flags = 0;
		sigemptyset(&sa.sa_mask);

		for (int sig : {SIGINT, SIGTERM, SIGQUIT, SIGHUP})
			if (sigaction(sig, &sa, nullptr) < 0)
				throw std::runtime_error("Failed to install signal handler.");

		signal(SIGPIPE, SIG_IGN);
	}

	void Server::StartNC()
	{
		this->_serverFD = socket(AF_INET, SOCK_STREAM, 0);
		if (this->_serverFD < 0)
			throw std::runtime_error("Failed to create server socket.");
		int opt = 1;
		sockaddr_in server{};
		server.sin_family = AF_INET;
		server.sin_addr.s_addr = INADDR_ANY;
		server.sin_port = htons(Defines::PORT);

		setsockopt(this->_serverFD, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

		if (bind(this->_serverFD, reinterpret_cast<sockaddr *>(&server), sizeof(server)) < 0)
			throw std::runtime_error("Failed to bind server FD.");
		LoggerLib::LogInfo("- Matt_daemon: Server socket binded for FD ", this->_serverFD, ".");
		if (listen(this->_serverFD, 10) < 0)
			throw std::runtime_error("Failed to listen on the server FD.");
		LoggerLib::LogInfo("- Matt_daemon: Server is listeting on FD ", this->_serverFD, ".");
		this->_readfds = fd_set{};
	}

	void Server::CloseDaemon()
	{
		if (_lockFD < 0)
			return;
		close(this->_lockFD);
		remove(Defines::LOCK_PATH);
		this->_lockFD = -1;
	}

	void Server::CloseNC()
	{
		if (this->_serverFD >= 0)
			close(this->_serverFD);
		this->_serverFD = -1;
	}

	void Server::Loop()
	{
		LoggerLib::LogInfo("Server Loop Start.");
		while (this->_shutdownRequired.load() == false)
		{
			if (HandleConnections() == false)
				continue;
			for (auto it = this->_clients.begin(); it != this->_clients.end();)
			{
#ifdef BONUS
				bool hasData = FD_ISSET(it->first, &this->_readfds) || (SSL_pending(it->second->_SSL_Connection) > 0);
#else
				bool hasData = FD_ISSET(it->first, &this->_readfds);
#endif

				if (!hasData)
				{
					++it;
					continue;
				}

				ssize_t valread = 0;
				std::memset(this->_buffer.data(), 0, this->_buffer.size());

#ifdef BONUS
				valread = SSL_read(it->second->_SSL_Connection, this->_buffer.data(), this->_buffer.size() - 1);
				if (valread <= 0 && it->second->_isRshell == false)
#else
				valread = recv(it->first, this->_buffer.data(), 1024 - 1, 0);
				if (valread <= 0)
#endif
				{
					it = this->_clients.erase(it);
					continue;
				}

				if (valread > 0 && this->_buffer[valread - 1] == '\n')
					this->_buffer[valread - 1] = '\0';

#ifdef BONUS
				if (it->second->_isAuthenticated == false)
				{
					if (sha256(std::string(this->_buffer.data())) == std::string(Defines::PASSWORD_HASH))
					{
						OPENSSL_cleanse(this->_buffer.data(), this->_buffer.size()); // clean password on RAM
						const std::string connect_msg = "Connected!\nEnter username: ";
						SSL_write(it->second->_SSL_Connection, connect_msg.c_str(), connect_msg.size());
						it->second->_isAuthenticated = true;
						LoggerLib::LogInfo("- Matt_daemon: User ", it->second->_fd, " authentication: Success.");
					}
					else
					{
						OPENSSL_cleanse(this->_buffer.data(), this->_buffer.size());
						const std::string retry_msg = "Invalid password.\nEnter Password: ";
						LoggerLib::LogInfo("- Matt_daemon: User ", it->second->_fd,
										   " authentication: Invalid password.");
						SSL_write(it->second->_SSL_Connection, retry_msg.c_str(), retry_msg.size());
					}
					++it;
					continue;
				}
				std::string stringed(this->_buffer.data());
				if (std::all_of(stringed.begin(), stringed.end(), std::iswspace) == true)
				{
					if (it->second->_username.empty() == true)
					{
						std::string prompt = "Invalid username!\nEnter username: ";
						SSL_write(it->second->_SSL_Connection, prompt.c_str(), prompt.size());
					}
					it++;
					continue;
				}
				if (it->second->_username.empty() == true)
				{
					it->second->_username = std::string(this->_buffer.data());
					const std::string connect_msg = "Username set as : " + it->second->_username + "!\n";
					SSL_write(it->second->_SSL_Connection, connect_msg.c_str(), connect_msg.size());
					it++;
					continue;
				}
				// LoggerLib::LogInfo(it->second->_isRshell);
				if (it->second->_isRshell == false && std::string(this->_buffer.data()) == "shell")
				{
					// shell demand
					it->second->_isRshell = true;
					SSL_write(it->second->_SSL_Connection, Defines::ROOT_PROMPT, std::strlen(Defines::ROOT_PROMPT));
					++it;
					continue;
				}
				if (it->second->_isRshell == true)
				{
					/*
						if user with shell CRTL+C and server is full -> server is full
					*/
					while (valread > 0 && (this->_buffer[valread - 1] == '\n' || this->_buffer[valread - 1] == '\r'))
						this->_buffer[--valread] = '\0';

					if (std::strcmp(this->_buffer.data(), "exit") == 0)
					{
						it->second->_isRshell = false;
						SSL_write(it->second->_SSL_Connection, Defines::EXIT_SHELL,
								  std::strlen(Defines::PASSWORD_HASH));
						++it;
						continue;
					}
					std::string raw_cmd = this->_buffer.data();

					setenv("USER_CMD", raw_cmd.c_str(), 1);
					FILE *fp = popen(Defines::WRAPPED_CMD, "r");
					if (fp == nullptr)
					{
						LoggerLib::LogInfo("- Matt_daemon: LOGGGGG");
						SSL_write(it->second->_SSL_Connection, Defines::COMMAND_FAILED, std::strlen(Defines::COMMAND_FAILED));
						++it;
						continue;
					}

					char user_cmd[1024];
					while (fgets(user_cmd, sizeof(user_cmd), fp) != nullptr)
						SSL_write(it->second->_SSL_Connection, user_cmd, std::strlen(user_cmd));
					pclose(fp);

					SSL_write(it->second->_SSL_Connection, Defines::ROOT_PROMPT, strlen(Defines::ROOT_PROMPT));
					++it;
					continue;
				}
#endif
				LoggerLib::LogInfo("- Matt_daemon: User ", it->second->_username, " input: ", this->_buffer.data());
				it++;
			}
		}
	}

	bool Server::CanCreate()
	{
		return !std::filesystem::exists(MattDaemon::Defines::LOCK_PATH);
	}

	void Server::HandlePID(pid_t pid, std::string error_message, std::string parent_message)
	{
		if (pid < 0)
		{
			std::string error = "\033[1;31m[ERROR] " + error_message + "\033[0;m";
			throw std::runtime_error(error);
		}
		else if (pid > 0)
		{
			std::cout << "\033[1;37m[INFO] " << parent_message << "\033[0;m" << std::endl;
			exit(0);
		}
	}

	void Server::CreateLock()
	{
		this->_lockFD = open(Defines::LOCK_PATH, O_CREAT | O_CLOEXEC, 0600);

		if (this->_lockFD < 0)
			throw std::runtime_error("\033[1;31m[ERROR] Failed to open an exclusive lock file.\033[0;m");
		else if (flock(this->_lockFD, LOCK_EX) != 0)
			throw std::runtime_error("\033[1;31m[ERROR] Failed to flock the lock file.\033[0;m");
	}

#ifdef BONUS

	SSL *Server::HandleSSL(uint64_t socket)
	{
		SSL *ssl = SSL_new(this->_ctx);
		SSL_set_fd(ssl, socket);
		if (SSL_accept(ssl) <= 0)
		{
			LoggerLib::LogWarning("Invalid SSL connection! Client ", socket, " refused.");
			SSL_free(ssl);
			close(socket);
			return nullptr;
		}
		return ssl;
	}

	void Server::StartSSL()
	{
		this->_ctx = SSL_CTX_new(TLS_server_method());
		if (this->_ctx == nullptr ||
			SSL_CTX_use_certificate_file(this->_ctx, "/MD/certs/cert.pem", SSL_FILETYPE_PEM) <= 0 ||
			SSL_CTX_use_PrivateKey_file(this->_ctx, "/MD/certs/key.pem", SSL_FILETYPE_PEM) <= 0)
		{
			throw std::runtime_error("Failed to initialized SSL ctx.");
		}
	}

	std::string Server::sha256(const std::string &input)
	{
		unsigned char hash[EVP_MAX_MD_SIZE];
		unsigned int length = 0;
		EVP_MD_CTX *ctx = EVP_MD_CTX_new();
		if (!ctx)
			return nullptr;

		if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
			EVP_DigestUpdate(ctx, input.data(), input.size()) != 1 || EVP_DigestFinal_ex(ctx, hash, &length) != 1)
		{
			EVP_MD_CTX_free(ctx);
			return nullptr;
		}
		EVP_MD_CTX_free(ctx);

		std::ostringstream oss;
		oss << std::hex << std::setfill('0');
		for (unsigned int i = 0; i < length; i++)
			oss << std::setw(2) << static_cast<int>(hash[i]); // setw(2) for hex number 2 bytes
		return oss.str();
	}

#endif

	bool Server::HandleConnections()
	{
		FD_ZERO(&this->_readfds);
		FD_SET(this->_serverFD, &this->_readfds);

		int maxSD = this->_serverFD;

		for (auto &&client : this->_clients)
		{
			FD_SET(client.first, &this->_readfds);
			if (client.first > maxSD)
				maxSD = client.first;
		}
		if (select(maxSD + 1, &this->_readfds, nullptr, nullptr, nullptr) < 0)
			return false;

		if (FD_ISSET(this->_serverFD, &this->_readfds))
		{
			sockaddr_in clientAddr;
			socklen_t addrLen = sizeof(clientAddr);
			int socket = accept(this->_serverFD, reinterpret_cast<sockaddr *>(&clientAddr), &addrLen);
			if (socket <= 0)
				return true;
			if (this->_clients.size() >= Defines::MAX_CLIENT)
			{
				LoggerLib::LogWarning("Max connection reached! Client ", socket, " refused.");
#ifdef BONUS
				SSL *ssl = HandleSSL(socket);
				if (ssl == nullptr)
					return true;
				const std::string refuse_MSG = "Connexion refused. Server is full.\n";
				SSL_write(ssl, refuse_MSG.c_str(), refuse_MSG.size());
				SSL_shutdown(ssl);
				SSL_free(ssl);
#else
				send(socket, "Connexion refused. Server is full.\n", 36, 0);
				close(socket);
#endif
				return true;
			}
#ifdef BONUS
			SSL *ssl = HandleSSL(socket);
			if (ssl == nullptr)
				return true;
			this->_clients[socket] = std::make_unique<Client>(static_cast<uint64_t>(socket), ssl);
			const std::string retry_msg = "Enter Password: ";
			SSL_write(ssl, retry_msg.c_str(), retry_msg.size());
#else
			this->_clients[socket] = std::make_unique<Client>(static_cast<uint64_t>(socket));
#endif
		}
		return true;
	}

	void Server::HandleSignals(int)
	{
		LoggerLib::LogInfo("Signal");
		Server *serv = Server::_instance.load();
		serv->_shutdownRequired.store(true);
	}

	Server::Server()
	{
		this->_clients = std::unordered_map<int, std::unique_ptr<Client>>();
	}

	Server::~Server()
	{
#ifdef BONUS
		SSL_CTX_free(this->_ctx);
#endif
		CloseNC();
		CloseDaemon();
		LoggerLib::Tintin_reporter::Shutdown();
	}
} // namespace MattDaemon

/*
// g++ -Wall -Wextra server_tls.cpp -o server_tls -lssl -lcrypto
// openssl req -x509 -newkey rsa:2048 -keyout key.pem -out cert.pem -sha256 -days 365 -nodes -subj "/CN=localhost"
// for test cpdump -i lo -nn -A port 1337
// openssl s_client -connect 127.0.0.1:1337 -quiet
*/