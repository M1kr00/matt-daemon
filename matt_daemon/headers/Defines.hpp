#ifndef __DEFINES_HPP__
#define __DEFINES_HPP__

namespace MattDaemon::Defines
{
    constexpr char LOCK_PATH[] = "/var/lock/matt_daemon.lock";
    constexpr char LOG_PATH[] = "/var/log/-matt_daemon/matt_daemon.log";

#ifdef BONUS
    constexpr char PASSWORD_HASH[]  = "5e884898da28047151d0e56f8dc6292773603d0d6aabbdd62a11ef721d1542d8";
    constexpr char EXIT_SHELL[] = "Exited shell.\n";
    constexpr char COMMAND_FAILED[] = "Failed to run command\n# ";
    constexpr char ROOT_PROMPT[] = "# ";
    constexpr char WRAPPED_CMD[] = "ulimit -t 2 -f 2048 -u 15 2>/dev/null; "
					    "timeout -k 1 5s sh -c \"$USER_CMD\" </dev/null 2>&1 | head -c 32768";
#endif 
    constexpr uint32_t PORT = 3207;
    constexpr uint32_t PORT_TLS = 3208;

    constexpr uint8_t MAX_CLIENT=3;

} // namespace MattDaemon::Defines


#endif // __DEFINES_HPP__