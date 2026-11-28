#include "core/WindowsInstallerTrust.h"

#include <QCryptographicHash>
#include <QDir>
#include <windows.h>
#include <softpub.h>
#include <wintrust.h>

namespace te {
namespace {
using Status = WindowsInstallerTrust::Status;

Status verify(WINTRUST_DATA& trust, const QByteArray& publisherSha256) {
    GUID policy = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    const LONG result = WinVerifyTrust(nullptr, &policy, &trust);
    Status status = Status::VerificationFailed;
    if (result == TRUST_E_NOSIGNATURE) {
        status = Status::Unsigned;
    } else if (result == ERROR_SUCCESS) {
        const auto module = GetModuleHandleW(L"wintrust.dll");
        const auto getData = module ? reinterpret_cast<decltype(&WTHelperProvDataFromStateData)>(
            GetProcAddress(module, "WTHelperProvDataFromStateData")) : nullptr;
        const auto getSigner = module ? reinterpret_cast<decltype(&WTHelperGetProvSignerFromChain)>(
            GetProcAddress(module, "WTHelperGetProvSignerFromChain")) : nullptr;
        auto* data = getData ? getData(trust.hWVTStateData) : nullptr;
        const auto* signer = data && getSigner ? getSigner(data, 0, FALSE, 0) : nullptr;
        if (signer && signer->csCertChain && signer->pasCertChain) {
            const auto* cert = signer->pasCertChain[0].pCert;
            if (cert && cert->pbCertEncoded && cert->cbCertEncoded) {
                const QByteArrayView der(reinterpret_cast<const char*>(cert->pbCertEncoded), cert->cbCertEncoded);
                const auto fingerprint = QCryptographicHash::hash(der, QCryptographicHash::Sha256).toHex();
                status = fingerprint == publisherSha256.toLower() ? Status::Trusted : Status::WrongPublisher;
            }
        }
    }
    trust.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust(nullptr, &policy, &trust);
    return status;
}
}

WindowsInstallerTrust::WindowsInstallerTrust(const QString& path, const QByteArray& publisherSha256) {
    if (publisherSha256.isEmpty()) {
        status_ = Status::Unconfigured;
        return;
    }
    const auto nativePath = QDir::toNativeSeparators(path).toStdWString();
    const HANDLE file = CreateFileW(nativePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    file_ = file;

    WINTRUST_FILE_INFO info{};
    info.cbStruct = sizeof(info);
    info.pcwszFilePath = nativePath.c_str();
    info.hFile = file;

    WINTRUST_DATA trust{};
    trust.cbStruct = sizeof(trust);
    trust.dwUIChoice = WTD_UI_NONE;
    trust.fdwRevocationChecks = WTD_REVOKE_WHOLECHAIN;
    trust.dwUnionChoice = WTD_CHOICE_FILE;
    trust.pFile = &info;
    trust.dwStateAction = WTD_STATEACTION_VERIFY;
    // WTD_DISABLE_MD2_MD4 is missing from some MinGW SDK headers.
    constexpr DWORD disableLegacyHashes = 0x00002000;
    trust.dwProvFlags = WTD_REVOCATION_CHECK_CHAIN_EXCLUDE_ROOT | disableLegacyHashes;
    status_ = verify(trust, publisherSha256);
}

WindowsInstallerTrust::~WindowsInstallerTrust() {
    if (file_) CloseHandle(file_);
}
}
