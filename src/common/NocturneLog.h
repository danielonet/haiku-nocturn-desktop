/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_LOG_H
#define NOCTURNE_LOG_H


// One log folder for the whole suite: ~/config/settings/Nocturne/logs, one file per program
// (NocturneDock.log, NocturneVitals.log, ...). A program calls Log::Start() first in main() and
// Log::Stop() last. It logs what a bug report needs: the start and the end, every error and
// every exception with a stack trace, and a crash (a signal) with the stack at the crash.
// A program that has a "started" line but no "closed" line after it died: look at the lines
// above the next "started".
//
// Logs stay small: a file that passes kMaxSize is moved to NAME.log.1 (replacing the older
// one), so a program never keeps more than twice that, and a message that repeats is written
// once with a count. Nothing is logged for every redraw or every message.
//
//	Nocturne::Log::Start("NocturneDock");
//	Nocturne::Log::Info("pinned %d items", count);
//	Nocturne::Log::Error("cannot open %s: %s", path, strerror(status));
//
// Every window and application class of a program takes the exceptions of its message loop
// with NOCTURNE_GUARDED_DISPATCH(BWindow, "DockWindow") in its public section.
// `nocturne_logs` collects the logs, with the system information, into one file to send along
// with a bug report.

#include <dlfcn.h>
#include <errno.h>
#include <exception>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <time.h>
#include <typeinfo>
#include <unistd.h>

// The gcc 2.95 of the 32-bit Haiku has no <cxxabi.h>: there the stack traces keep the mangled
// names and an uncaught exception is not described.
#if __GNUC__ >= 3
#	include <cxxabi.h>
#	define NOCTURNE_HAVE_CXXABI 1
#endif

#include <FindDirectory.h>
#include <Message.h>
#include <OS.h>

#include "NocturneSystem.h"

namespace Nocturne {
namespace Log {


static const off_t kMaxSize = 96 * 1024;
static const int32 kMaxFrames = 24;


struct State {
	char name[64];
	char path[B_PATH_NAME_LENGTH + 64];
	char last[256];
	int32 repeats;
	bigtime_t lastTime;
	bool started;
	bool stopped;
	pthread_mutex_t lock;
};


inline State&
_State()
{
	static State state = {"", "", "", 0, 0, false, false, PTHREAD_MUTEX_INITIALIZER};
	return state;
}


inline void
_Rotate(State& state)
{
	struct stat info;
	if (stat(state.path, &info) != 0 || info.st_size < kMaxSize)
		return;
	char older[sizeof(state.path) + 4];
	snprintf(older, sizeof(older), "%s.1", state.path);
	rename(state.path, older);
}


// appends one line; the file is opened for every line, so the log survives a crash and a
// program that logs rarely holds no file open
inline void
_Append(State& state, const char* level, const char* text)
{
	if (state.path[0] == '\0')
		return;
	time_t now = time(NULL);
	struct tm local;
	localtime_r(&now, &local);
	char stamp[32];
	strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);

	char line[2048];
	int length = snprintf(line, sizeof(line), "%s [%s:%d] %-5s %s\n", stamp, state.name,
		static_cast<int>(getpid()), level, text);
	if (length < 0)
		return;
	if (length >= static_cast<int>(sizeof(line))) {
		length = sizeof(line) - 1;
		line[length - 1] = '\n';
	}
	int file = open(state.path, O_WRONLY | O_APPEND | O_CREAT, 0644);
	if (file < 0)
		return;
	write(file, line, length);
	close(file);
}


inline void
_Flush(State& state)
{
	if (state.repeats > 0) {
		char text[96];
		snprintf(text, sizeof(text), "(the last message repeated %d more times)",
			static_cast<int>(state.repeats));
		_Append(state, "INFO", text);
		state.repeats = 0;
	}
}


// the common writer: takes the lock, drops a message that repeats within ten seconds
inline void
_Write(const char* level, const char* text)
{
	State& state = _State();
	pthread_mutex_lock(&state.lock);
	bigtime_t now = system_time();
	char key[sizeof(state.last)];
	strlcpy(key, level, sizeof(key));
	strlcat(key, " ", sizeof(key));
	strlcat(key, text, sizeof(key));
	if (strcmp(key, state.last) == 0 && now - state.lastTime < 10000000) {
		state.repeats++;
	} else {
		_Flush(state);
		_Rotate(state);
		_Append(state, level, text);
		strlcpy(state.last, key, sizeof(state.last));
	}
	state.lastTime = now;
	pthread_mutex_unlock(&state.lock);
}


inline void
_WriteFormat(const char* level, const char* format, va_list arguments)
{
	char text[1536];
	vsnprintf(text, sizeof(text), format, arguments);
	_Write(level, text);
}


inline void
Info(const char* format, ...) __attribute__((format(printf, 1, 2)));
inline void
Info(const char* format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	_WriteFormat("INFO", format, arguments);
	va_end(arguments);
}


inline void
Error(const char* format, ...) __attribute__((format(printf, 1, 2)));
inline void
Error(const char* format, ...)
{
	va_list arguments;
	va_start(arguments, format);
	_WriteFormat("ERROR", format, arguments);
	va_end(arguments);
}


// the stack as "#0 symbol+offset" lines, found by following the frame pointers (the programs
// are built with -fno-omit-frame-pointer); the first frame is the instruction pointer when it
// is known
// The readable form of a mangled name, to be freed with free(); NULL when it cannot be made.
inline char*
_Demangle(const char* mangled)
{
#ifdef NOCTURNE_HAVE_CXXABI
	int status = 0;
	return abi::__cxa_demangle(mangled, NULL, NULL, &status);
#else
	return NULL;
#endif
}


// The type of the exception being handled, NULL when there is none or it cannot be told.
inline const std::type_info*
_CurrentExceptionType()
{
#ifdef NOCTURNE_HAVE_CXXABI
	return abi::__cxa_current_exception_type();
#else
	return NULL;
#endif
}


inline size_t
_StackTrace(char* buffer, size_t size, void* instruction, void** frame)
{
	thread_info info;
	addr_t low = 0;
	addr_t high = ~static_cast<addr_t>(0);
	if (get_thread_info(find_thread(NULL), &info) == B_OK) {
		low = reinterpret_cast<addr_t>(info.stack_base);
		high = reinterpret_cast<addr_t>(info.stack_end);
	}

	size_t used = 0;
	buffer[0] = '\0';
	void* addresses[kMaxFrames];
	int32 count = 0;
	if (instruction != NULL)
		addresses[count++] = instruction;
	for (void** at = frame; count < kMaxFrames && at != NULL; ) {
		addr_t position = reinterpret_cast<addr_t>(at);
		if (position < low || position + 2 * sizeof(void*) > high
			|| (position & (sizeof(void*) - 1)) != 0)
			break;
		void* returnAddress = at[1];
		void** next = static_cast<void**>(at[0]);
		if (returnAddress == NULL)
			break;
		addresses[count++] = returnAddress;
		if (next <= at)
			break;
		at = next;
	}

	for (int32 i = 0; i < count && used + 160 < size; i++) {
		Dl_info symbol;
		const char* name = "?";
		const char* image = "";
		long offset = 0;
		char* demangled = NULL;
		if (dladdr(addresses[i], &symbol) != 0) {
			if (symbol.dli_sname != NULL) {
				demangled = _Demangle(symbol.dli_sname);
				name = demangled != NULL ? demangled : symbol.dli_sname;
				offset = static_cast<char*>(addresses[i]) - static_cast<char*>(symbol.dli_saddr);
			}
			if (symbol.dli_fname != NULL) {
				image = strrchr(symbol.dli_fname, '/');
				image = image != NULL ? image + 1 : symbol.dli_fname;
			}
		}
		int written = snprintf(buffer + used, size - used, "    #%d %s+%ld (%s) [%p]\n",
			static_cast<int>(i), name, offset, image, addresses[i]);
		free(demangled);
		if (written < 0)
			break;
		used += written;
	}
	return used;
}


// a message with the stack trace of this place, in one write so the lines stay together
inline void
_WriteWithStack(const char* level, const char* text, void* instruction, void** frame)
{
	char stack[3072];
	_StackTrace(stack, sizeof(stack), instruction, frame);
	char all[4608];
	snprintf(all, sizeof(all), "%s\n%s", text, stack);
	// the trailing newline of the stack is dropped: _Append adds its own
	size_t length = strlen(all);
	if (length > 0 && all[length - 1] == '\n')
		all[length - 1] = '\0';
	_Write(level, all);
}


inline void
_Describe(char* buffer, size_t size)
{
	buffer[0] = '\0';
	const std::type_info* type = _CurrentExceptionType();
	char* demangled = NULL;
	if (type != NULL)
		demangled = _Demangle(type->name());
	const char* typeName = demangled != NULL ? demangled : (type != NULL ? type->name() : "?");
	try {
		throw;
	} catch (const std::exception& exception) {
		snprintf(buffer, size, "%s: %s", typeName, exception.what());
	} catch (...) {
		snprintf(buffer, size, "%s", typeName);
	}
	free(demangled);
}


// to be called inside a catch block: logs the exception that is being handled, with where it
// was caught (the stack is the catch site: the throw site is gone by then; a crash or an
// uncaught exception logs the full stack)
inline void
Exception(const char* where, const BMessage* message = NULL)
{
	char what[512];
	_Describe(what, sizeof(what));
	char text[1024];
	if (message != NULL) {
		// the four characters of the message code, in reading order
		uint32 code = message->what;
		char name[5] = {static_cast<char>(code >> 24), static_cast<char>(code >> 16),
			static_cast<char>(code >> 8), static_cast<char>(code), '\0'};
		for (int i = 0; i < 4; i++) {
			if (name[i] < 32 || name[i] > 126)
				name[i] = '?';
		}
		snprintf(text, sizeof(text), "exception in %s while handling '%s': %s", where, name,
			what);
	} else
		snprintf(text, sizeof(text), "exception in %s: %s", where, what);
	// the address of this very place, so the frame that caught the exception is in the trace
	void* here = &&caught;
caught:
	_WriteWithStack("ERROR", text, here, static_cast<void**>(__builtin_frame_address(0)));
}


inline const char*
_SignalName(int signal)
{
	switch (signal) {
		case SIGSEGV: return "SIGSEGV (bad memory access)";
		case SIGABRT: return "SIGABRT (abort)";
		case SIGILL: return "SIGILL (illegal instruction)";
		case SIGFPE: return "SIGFPE (arithmetic error)";
		case SIGBUS: return "SIGBUS (bus error)";
		default: return "signal";
	}
}


// a crash: logged with the stack at the fault, then the default action runs again, so Haiku's
// own crash dialog still comes up
inline void
_OnSignal(int signal, siginfo_t* info, void* context)
{
	State& state = _State();
	char text[256];
	snprintf(text, sizeof(text), "CRASH: %s at address %p", _SignalName(signal),
		info != NULL ? info->si_addr : NULL);

	void* instruction = NULL;
	void** frame = static_cast<void**>(__builtin_frame_address(0));
#if defined(__x86_64__)
	if (context != NULL) {
		ucontext_t* user = static_cast<ucontext_t*>(context);
		instruction = reinterpret_cast<void*>(user->uc_mcontext.rip);
		frame = reinterpret_cast<void**>(user->uc_mcontext.rbp);
	}
#endif
	// not async-signal-safe (no lock is taken, the buffers are on the stack), but the process
	// is on its way out and a line that is lost is the worst case
	char stack[3072];
	_StackTrace(stack, sizeof(stack), instruction, frame);
	char all[3600];
	snprintf(all, sizeof(all), "%s\n%s", text, stack);
	size_t length = strlen(all);
	if (length > 0 && all[length - 1] == '\n')
		all[length - 1] = '\0';
	_Append(state, "FATAL", all);
}


inline void
_OnTerminate()
{
	State& state = _State();
	char what[512] = "no active exception";
	if (_CurrentExceptionType() != NULL)
		_Describe(what, sizeof(what));
	char text[640];
	snprintf(text, sizeof(text), "CRASH: uncaught exception (%s)", what);
	char stack[3072];
	_StackTrace(stack, sizeof(stack), NULL, static_cast<void**>(__builtin_frame_address(0)));
	char all[3800];
	snprintf(all, sizeof(all), "%s\n%s", text, stack);
	size_t length = strlen(all);
	if (length > 0 && all[length - 1] == '\n')
		all[length - 1] = '\0';
	_Append(state, "FATAL", all);
	abort();
}


inline void
_OnExit()
{
	State& state = _State();
	if (state.started && !state.stopped) {
		_Flush(state);
		_Append(state, "INFO", "exit without Log::Stop()");
	}
}


// the first call of a program: names the log, writes the start line, installs the crash
// handlers
inline void
Start(const char* program)
{
	State& state = _State();
	pthread_mutex_lock(&state.lock);
	if (state.started) {
		pthread_mutex_unlock(&state.lock);
		return;
	}
	strlcpy(state.name, program, sizeof(state.name));

	char folder[B_PATH_NAME_LENGTH];
	if (find_directory(B_USER_SETTINGS_DIRECTORY, 0, true, folder, sizeof(folder)) == B_OK) {
		strlcat(folder, "/Nocturne", sizeof(folder));
		mkdir(folder, 0755);
		strlcat(folder, "/logs", sizeof(folder));
		mkdir(folder, 0755);
		snprintf(state.path, sizeof(state.path), "%s/%s.log", folder, program);
	}
	state.started = true;
	_Rotate(state);

	struct utsname system;
	char text[512] = "started";
	if (uname(&system) == 0) {
		char kernel[256];
		snprintf(kernel, sizeof(kernel), "%s %s %s", system.sysname, system.release,
			system.version);

		// on a fork of Haiku, such as RenkuOS, uname() still says Haiku
		char dataFolder[1024];
		char description[384];
		if (SystemDataFolder(dataFolder, sizeof(dataFolder)))
			DescribeSystemAt(dataFolder, kernel, description, sizeof(description));
		else
			snprintf(description, sizeof(description), "%s", kernel);
		snprintf(text, sizeof(text), "started (%s)", description);
	}
	_Append(state, "INFO", text);
	pthread_mutex_unlock(&state.lock);

	struct sigaction action;
	memset(&action, 0, sizeof(action));
	action.sa_sigaction = _OnSignal;
	action.sa_flags = SA_SIGINFO | SA_RESETHAND;
	sigemptyset(&action.sa_mask);
	const int signals[] = {SIGSEGV, SIGABRT, SIGILL, SIGFPE, SIGBUS};
	for (size_t i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
		sigaction(signals[i], &action, NULL);
	std::set_terminate(_OnTerminate);
	atexit(_OnExit);
}


// the last call of main(): the program ended on its own terms
inline void
Stop()
{
	State& state = _State();
	pthread_mutex_lock(&state.lock);
	_Flush(state);
	_Append(state, "INFO", "closed");
	state.stopped = true;
	pthread_mutex_unlock(&state.lock);
}


}	// namespace Log
}	// namespace Nocturne


// for a class of BWindow or BApplication: the exceptions of its message loop are logged and
// the loop goes on, instead of the program ending
#define NOCTURNE_GUARDED_DISPATCH(Base, name) \
	virtual void DispatchMessage(BMessage* message, BHandler* handler) \
	{ \
		try { \
			Base::DispatchMessage(message, handler); \
		} catch (...) { \
			Nocturne::Log::Exception(name, message); \
		} \
	}


// the same for a class that has its own message filter: it calls the method, which ends with
// the base class's DispatchMessage()
#define NOCTURNE_GUARDED_DISPATCH_TO(method, name) \
	virtual void DispatchMessage(BMessage* message, BHandler* handler) \
	{ \
		try { \
			method(message, handler); \
		} catch (...) { \
			Nocturne::Log::Exception(name, message); \
		} \
	}


#endif	// NOCTURNE_LOG_H
