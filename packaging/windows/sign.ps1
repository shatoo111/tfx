param(
    [Parameter(Mandatory = $true)][string]$Path,
    [string]$PublisherSha256 = $env:TFX_WINDOWS_PUBLISHER_SHA256,
    [string]$TimestampUrl = $env:TFX_WINDOWS_TIMESTAMP_URL
)

$ErrorActionPreference = 'Stop'
if ($PublisherSha256 -notmatch '^[0-9a-fA-F]{64}$') {
    throw 'Set TFX_WINDOWS_PUBLISHER_SHA256 to the SHA-256 of the public code-signing certificate (DER).'
}
if ($TimestampUrl -notmatch '^https?://\S+$') {
    throw 'Set TFX_WINDOWS_TIMESTAMP_URL to the RFC 3161 URL supplied by the signing provider.'
}

function Get-CertificateSha256($Certificate) {
    [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($Certificate.RawData))
}

$signer = Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert |
    Where-Object { $_.HasPrivateKey -and (Get-CertificateSha256 $_) -eq $PublisherSha256 } |
    Select-Object -First 1
if (!$signer) {
    throw 'The trusted TFX code-signing certificate and its signing provider must be available to this account.'
}

$signTool = Get-Command signtool.exe -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
if (!$signTool) {
    $sdk = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits/10/bin'
    $signTool = Get-ChildItem -LiteralPath $sdk -Directory |
        Where-Object Name -match '^\d+\.\d+\.\d+\.\d+$' |
        Sort-Object { [version]$_.Name } -Descending |
        ForEach-Object { Join-Path $_.FullName 'x64/signtool.exe' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } |
        Select-Object -First 1
}
if (!$signTool) { throw 'Install SignTool from the Windows SDK.' }

$file = (Resolve-Path -LiteralPath $Path).Path
& $signTool sign /sha1 $signer.Thumbprint /fd SHA256 /tr $TimestampUrl /td SHA256 $file
if ($LASTEXITCODE) { throw 'SignTool could not sign and timestamp the Windows artifact.' }
& $signTool verify /pa /tw $file
if ($LASTEXITCODE) { throw 'SignTool could not verify the timestamped Authenticode signature.' }
$signature = Get-AuthenticodeSignature -LiteralPath $file
if ($signature.Status -ne 'Valid' -or $signature.SignatureType -ne 'Authenticode' -or
    !$signature.TimeStamperCertificate -or (Get-CertificateSha256 $signature.SignerCertificate) -ne $PublisherSha256) {
    throw 'The Windows artifact must have a valid timestamped Authenticode signature from the pinned TFX publisher.'
}
