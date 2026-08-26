#ifdef STRIPPED_BUILD
#include <Logger/StrippedLogger.h>
#define LOG_JSON(txt, obj)
#else
#include <Logger/Logger.h>
#define LOG_JSON(txt, obj) LOGSTR() << txt << static_cast<json>(obj).dump(4);
#endif