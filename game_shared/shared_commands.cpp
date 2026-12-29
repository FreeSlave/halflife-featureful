#include "shared_commands.h"
#include "logger.h"
#include "filesystem_utils.h"

#if CLIENT_DLL
#include "cl_dll.h"

#define CMD_ARGC	(*gEngfuncs.Cmd_Argc)
#define CMD_ARGV	(*gEngfuncs.Cmd_Argv)
#else
#include "extdll.h"
#include "enginecallback.h"
#endif

void FileExistsCommand()
{
	if (!g_pFileSystem)
	{
		LOG("FileSystem module doesn't exist!\n");
		return;
	}

	const int argc = CMD_ARGC();
	for (int i=1; i<argc; ++i)
	{
		const char* fileName = CMD_ARGV(i);
		bool exists = g_pFileSystem->FileExists(fileName);
		LOG("%s %s\n", fileName, exists ? "exists" : "doesn't exist");
	}
}

void ListDirectoryCommand()
{
	if (!g_pFileSystem)
	{
		LOG("FileSystem module doesn't exist!\n");
		return;
	}

	if (CMD_ARGC() < 2)
	{
		LOG("usage: %s directory_name\n", CMD_ARGV(0));
		return;
	}

	const char* directoryName = CMD_ARGV(1);
	char pattern[128];
	snprintf(pattern, sizeof(pattern), "%s/*", directoryName);

	FileFindHandle_t handle;
	const char* name = g_pFileSystem->FindFirst(pattern, &handle, nullptr);

	if (name)
	{
		for (; name; name = g_pFileSystem->FindNext(handle))
		{
			LOG("%s\n", name);
		}
		g_pFileSystem->FindClose(handle);
	}
}
