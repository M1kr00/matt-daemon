#include "Server.hpp"

#include "Ext/LoggerLib/UtilityFunctions.hpp"
#include <iostream>
#include <unistd.h>

int main()
{
	MattDaemon::Server server;

	try
	{
		server.StartDaemon();
		server.StartSignalHandler();
		server.StartNC();
	#ifdef BONUS
		server.StartSSL();
		LoggerLib::LogInfo("- Matt_daemon: started. PID: ", getpid(), ". SSL: true.");
	#else
		LoggerLib::LogInfo("- Matt_daemon: started. PID: ", getpid(), ". SSL: false.");
	#endif
	}
	catch (const std::runtime_error &e)
	{
		std::cerr << e.what() << std::endl;
		LoggerLib::LogError("- Matt_daemon: Failed to init. Shutting down...");
		exit(1);
	}

	server.Loop();
}