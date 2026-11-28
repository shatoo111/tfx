#pragma once

#include <QByteArray>
#include <QString>

namespace te {
class WindowsInstallerTrust final {
public:
    enum class Status { Trusted, Unconfigured, Unsigned, WrongPublisher, VerificationFailed };

    WindowsInstallerTrust(const QString& path, const QByteArray& publisherSha256);
    ~WindowsInstallerTrust();
    WindowsInstallerTrust(const WindowsInstallerTrust&) = delete;
    WindowsInstallerTrust& operator=(const WindowsInstallerTrust&) = delete;

    Status status() const { return status_; }

private:
    // Keep the verified file open without write/delete sharing through process launch.
    void* file_ = nullptr;
    Status status_ = Status::VerificationFailed;
};
}
