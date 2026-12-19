#pragma once
// -----------------------------------------------------------------------------
// FileDialog: the system "open file" dialog for OBJ models.
//   Windows: the common dialog; open() blocks until it is closed.
//   Linux:   zenity in a child process; open() returns at once.
// Either way, call poll() every frame to collect the result.
// -----------------------------------------------------------------------------
#include <optional>
#include <string>

class FileDialog {
public:
    FileDialog() = default;
    ~FileDialog();

    FileDialog(const FileDialog&)            = delete;
    FileDialog& operator=(const FileDialog&) = delete;

    void open();
    bool isOpen() const;

    // The chosen path, once per dialog. Empty while open and after a cancel.
    std::optional<std::string> poll();

    // Why the last dialog could not be shown; empty if it could.
    const std::string& error() const { return error_; }

private:
    std::string error_;
#ifdef _WIN32
    std::optional<std::string> result_;
#else
    void closePipe();

    int         pid_    = -1; // zenity process, -1 when no dialog is open
    int         pipe_   = -1; // read end of its stdout
    std::string output_;
#endif
};
