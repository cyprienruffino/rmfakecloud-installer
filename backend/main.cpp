// AppLoad backend for rmfakecloud-installer: runs the installer script
// (backend/rmfakecloud-installer) for the frontend.
//
// Switching clouds restarts xochitl, which closes this app with it: the
// switch runs as a transient systemd service of its own (systemd-run), which
// goes on once the app is gone. Its output goes to the state folder's
// last-switch.log, which the frontend shows the next time it opens.
#include "appload.h"

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include <fcntl.h>
#include <limits.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

// Must match ui/main.qml
constexpr int MSG_STATUS = 1;  // frontend -> backend: the status, please
constexpr int MSG_SWITCH = 2;  // "on" or "off": switch clouds
constexpr int MSG_RESTART = 3; // restart the proxy
constexpr int MSG_STATE = 100; // backend -> frontend: the script's status JSON
constexpr int MSG_ERROR = 101; // what went wrong
constexpr int MSG_LOG = 102;   // the last switch's log
constexpr int MSG_SWITCHING = 103; // the switch has started: close the app

const std::string LOG = "/home/root/.local/state/rmfakecloud-installer/last-switch.log";

std::string scriptPath()
{
    std::array<char, PATH_MAX> exe {};
    const ssize_t n = readlink("/proc/self/exe", exe.data(), exe.size() - 1);
    std::string dir = n > 0 ? std::string(exe.data(), n) : std::string(".");
    dir = dir.substr(0, dir.rfind('/'));
    return dir + "/rmfakecloud-installer";
}

// A program's output (stdout and stderr), run with these arguments, without
// a shell (looked for in PATH without a /); status: its exit status, or -1
// if it couldn't run or was killed
std::string run(std::vector<std::string> args, int *status)
{
    *status = -1;
    int fds[2];
    if (pipe2(fds, O_CLOEXEC) != 0) {
        return std::string("can't run ") + args[0] + ": " + strerror(errno);
    }
    std::vector<char *> argv;
    for (auto &arg : args) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid == 0) {
        dup2(fds[1], STDOUT_FILENO);
        dup2(fds[1], STDERR_FILENO);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    close(fds[1]);
    if (pid < 0) {
        close(fds[0]);
        return std::string("can't run ") + args[0] + ": " + strerror(errno);
    }
    std::string output;
    std::array<char, 4096> buffer {};
    ssize_t n;
    while ((n = read(fds[0], buffer.data(), buffer.size())) != 0) {
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        output.append(buffer.data(), n);
    }
    close(fds[0]);
    int wstatus = 0;
    while (waitpid(pid, &wstatus, 0) < 0) {
        if (errno != EINTR) {
            return output;
        }
    }
    if (WIFEXITED(wstatus)) {
        *status = WEXITSTATUS(wstatus);
        if (*status == 127 && output.empty()) {
            output = "can't run " + args[0];
        }
    } else if (WIFSIGNALED(wstatus)) {
        output += "\n" + args[0] + " was killed (signal " + std::to_string(WTERMSIG(wstatus)) + ")";
    }
    return output;
}

std::string readFile(const std::string &path)
{
    std::string contents;
    if (FILE *file = fopen(path.c_str(), "r")) {
        std::array<char, 4096> buffer {};
        size_t n;
        while ((n = fread(buffer.data(), 1, buffer.size(), file)) > 0) {
            contents.append(buffer.data(), n);
        }
        fclose(file);
    }
    return contents;
}

void sendStatus(appload::Connection &appload, const std::string &script)
{
    int status = 0;
    const std::string output = run({ script, "status" }, &status);
    if (status == 0) {
        appload.send(MSG_STATE, output);
    } else {
        appload.send(MSG_ERROR, output);
    }
}

} // namespace

int main(int argc, char *argv[])
{
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <appload socket path>" << std::endl;
        return 1;
    }
    appload::Connection appload;
    if (!appload.connect(argv[1])) {
        perror("connect");
        return 1;
    }
    const std::string script = scriptPath();

    appload::Message message;
    while (appload.receive(&message)) {
        switch (message.type) {
        case appload::MSG_TERMINATE:
            return 0;
        case appload::MSG_NEW_FRONTEND:
        case MSG_STATUS:
            sendStatus(appload, script);
            appload.send(MSG_LOG, readFile(LOG));
            break;
        case MSG_SWITCH: {
            if (message.contents != "on" && message.contents != "off") {
                break;
            }
            int status = 0;
            std::error_code ignored;
            std::filesystem::create_directories(LOG.substr(0, LOG.rfind('/')), ignored);
            const std::string output = run({ "systemd-run", "--unit=rmfakecloud-installer-switch", "--collect",
                                               "-p", "StandardOutput=truncate:" + LOG, "-p", "StandardError=inherit",
                                               script, message.contents },
                                           &status);
            if (status != 0) {
                appload.send(MSG_ERROR, output);
            } else {
                appload.send(MSG_SWITCHING, "");
            }
            break;
        }
        case MSG_RESTART: {
            int status = 0;
            const std::string output = run({ script, "restart" }, &status);
            if (status != 0) {
                appload.send(MSG_ERROR, output);
            }
            sendStatus(appload, script);
            break;
        }
        default:
            break;
        }
    }
    return 0;
}
