#ifndef __CLIENT_HPP__
#define __CLIENT_HPP__

#include <cstdint>
#include <string>
#include "Ext/LoggerLib/UtilityFunctions.hpp"

#ifdef BONUS
#include <openssl/ssl.h>
#endif
namespace MattDaemon
{
	class Client
	{
        friend class Server;
		private:
			uint64_t	_fd = 0;
			bool 		_isAuthenticated = false;
			std::string _username = "";
        
		#ifdef BONUS
			SSL 		*_SSL_Connection = nullptr;
			bool		_isRshell = false;
        #endif
		
		public:
			Client() {};

        #ifdef BONUS
			Client(uint64_t fd, SSL *ssl);
        #else
			Client(uint64_t fd);
        #endif
			Client(const Client &) = delete;
			~Client();
			Client &operator=(const Client &);
	};
} // namespace MattDaemon

#endif // __CLIENT_HPP__