#ifndef _LOGGER_H_
#define _LOGGER_H_

#include <circle/logger.h>

// Global logger instance
extern CLogger *g_pLogger;

// Helper macros
#define LOG_DEBUG(fmt, ...)   if (g_pLogger) g_pLogger->Write("DEBUG", LogDebug, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)    if (g_pLogger) g_pLogger->Write("INFO", LogMessage, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)    if (g_pLogger) g_pLogger->Write("WARN", LogWarning, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)   if (g_pLogger) g_pLogger->Write("ERROR", LogError, fmt, ##__VA_ARGS__)

#endif
