#include "FileDialog.hpp"

#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;
#endif

#ifdef _WIN32

FileDialog::~FileDialog() = default;

void FileDialog::open() {
    OPENFILENAMEA ofn = {};
    char fileBuffer[MAX_PATH] = "";
    ofn.lStructSize  = sizeof(ofn);
    ofn.hwndOwner    = nullptr;
    ofn.lpstrFile    = fileBuffer;
    ofn.nMaxFile     = MAX_PATH;
    ofn.lpstrFilter  = "Wavefront OBJ (*.obj)\0*.obj\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags        = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn))
        result_ = fileBuffer;
}

bool FileDialog::isOpen() const { return false; } // open() only returns once closed

std::optional<std::string> FileDialog::poll() {
    return std::exchange(result_, std::nullopt);
}

#else

namespace {
// Returns the exit code, or -1 if the process did not exit normally.
int waitForExit(pid_t pid) {
    int status = 0;
    while (waitpid(pid, &status, 0) == -1)
        if (errno != EINTR) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}
} // namespace

FileDialog::~FileDialog() {
    if (!isOpen()) return;
    kill(pid_, SIGTERM); // do not leave the dialog behind when the engine quits
    waitForExit(pid_);
    closePipe();
}

void FileDialog::open() {
    if (isOpen()) return;
    error_.clear();
    output_.clear();

    int fds[2];
    if (pipe2(fds, O_CLOEXEC) == -1) {
        error_ = std::string("Cannot open the file dialog: ") + std::strerror(errno);
        return;
    }
    fcntl(fds[0], F_SETFL, O_NONBLOCK); // poll() must never stall a frame

    const char* argv[] = {"zenity", "--file-selection", "--title=Import OBJ model",
                          "--file-filter=Wavefront OBJ (*.obj) | *.obj",
                          "--file-filter=All files | *", nullptr};
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
    pid_t pid = -1;
    const int result = posix_spawnp(&pid, argv[0], &actions, nullptr,
                                    const_cast<char* const*>(argv), environ);
    posix_spawn_file_actions_destroy(&actions);
    ::close(fds[1]);

    if (result != 0) {
        ::close(fds[0]);
        error_ = result == ENOENT
                     ? "zenity not found. Install it to import models: sudo apt install zenity"
                     : std::string("Cannot start zenity: ") + std::strerror(result);
        return;
    }
    pid_  = pid;
    pipe_ = fds[0];
}

bool FileDialog::isOpen() const { return pid_ != -1; }

std::optional<std::string> FileDialog::poll() {
    if (!isOpen()) return std::nullopt;

    char buffer[512];
    ssize_t count = 0;
    while ((count = read(pipe_, buffer, sizeof(buffer))) > 0)
        output_.append(buffer, static_cast<size_t>(count));
    if (count == -1 && (errno == EAGAIN || errno == EINTR)) return std::nullopt; // still open

    // End of output: zenity has exited. 0 = file chosen, 1 = cancelled.
    const int exitCode = waitForExit(pid_);
    pid_ = -1;
    closePipe();
    if (exitCode != 0 && exitCode != 1) error_ = "The file dialog failed, see the terminal output";
    if (exitCode != 0) return std::nullopt;

    if (!output_.empty() && output_.back() == '\n') output_.pop_back();
    if (output_.empty()) return std::nullopt;
    return std::move(output_);
}

void FileDialog::closePipe() {
    ::close(pipe_);
    pipe_ = -1;
}

#endif
