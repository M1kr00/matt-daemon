#include "Client.hpp"

#include <unistd.h>

namespace MattDaemon
{
	Client::~Client()
	{
	
	#ifdef BONUS
		SSL_shutdown(this->_SSL_Connection);
		SSL_free(this->_SSL_Connection);
	#endif
	
		close(this->_fd);
		if (this->_username.empty())
			this->_username = std::to_string(this->_fd);
		LoggerLib::LogInfo("- Matt_daemon: User ", this->_username, " : disconnected.");
	}

	Client &Client::operator=(const Client &src)
	{
		if (this == &src)
			return *this;
		this->_fd = src._fd;
		this->_isAuthenticated = src._isAuthenticated;
		this->_username = src._username;
	
	#ifdef BONUS
		this->_SSL_Connection = src._SSL_Connection;
	#endif
	
		return *this;
	}

#ifdef BONUS

	Client::Client(uint64_t fd, SSL *ssl) : _fd(fd)
	{
		_isAuthenticated = false;
		_username = "";
		_SSL_Connection = ssl;

		LoggerLib::LogInfo("- Matt_daemon: User ", this->_fd, " : connected. Authentification required : true");
	}
#else
	Client::Client(uint64_t fd) : _fd(fd)
	{
		_isAuthenticated = true;
		_username = std::to_string(fd);
		LoggerLib::LogInfo("- Matt_daemon: User ", this->_username, " : connected. Authentification required : false");
	}
#endif
} // namespace MattDaemon