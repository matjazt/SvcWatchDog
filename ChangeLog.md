# Changelog

## [v1.3.0](https://github.com/matjazt/SvcWatchDog/releases/tag/v1.3.0) (2026-12-19)

* support shutdown of the application via its REST API (optional **shutdownRest** section)
* support exit codes which mean that the application stopped intentionally, so its restart is logged without warnings (optional **intentionalExitCodes** parameter)
* fix rare cases when a stop request got lost during the start or restart of the application
* fix detection of applications which terminate with exit code 259
* fix a crash at startup when PATH contains inaccessible folders (**usePath**)
* quote the service path when installing the service (reinstall existing services to apply it)
* respect the **emailTimeoutOnShutdown** parameter
* migrate from Visual Studio project to CMake
* update documentation

## v1.2.0 (2026-08-27)

* support encrypted SMTP server address, username and source address (besides password)
* add **verifySsl** parameter to SMTP sections
* fix line endings in e-mails
* improve thread safety
* update dependencies

## [v1.1.0](https://github.com/matjazt/SvcWatchDog/releases/tag/v1.1.0) (2025-07-10)

* support log delivery by e-mail
* detect time skew situations, for example when computer wakes up from sleep mode, and temporarily ignore UDP ping timeouts
* rename distribution folder from "SvcWatchDogDist" to simply "dist"
* fix a lot of minor code issues
* update documentation
