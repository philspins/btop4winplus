# winget manifests

Draft manifests for the winget community repository (`microsoft/winget-pkgs`). Two packages:

* `philspins.btop4winplus`: standard build
* `philspins.btop4winplus-gpu`: GPU / sensor build (run from an elevated terminal)

Both install the release zip as a portable app and add the `btop4win` command.

## Publishing a release

1. Bump `Version` in `src/btop.cpp`, tag `vX.Y.Z` and let the release workflow publish the zips.
2. In each package folder copy the version folder to `X.Y.Z`, then update `PackageVersion`, `InstallerUrl`,
   `InstallerSha256` (upper case, from the `.sha256` asset) and `ReleaseDate`.
3. Check with `winget validate --manifest <folder>` and test with
   `winget settings --enable LocalManifestFiles; winget install --manifest <folder>`.
4. Submit the folder under `manifests/p/philspins/...` in a pull request to `microsoft/winget-pkgs`
   (or use `wingetcreate update philspins.btop4winplus --version X.Y.Z --urls <zip url> --submit`).

The `1.1.0` folders contain placeholder hash and date, they are not installable until the release exists.
