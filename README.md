# SvcWatchDog

[**SvcWatchDog**](https://github.com/matjazt/SvcWatchDog) is a Windows utility that operates like a Win32 service, enabling the execution and monitoring of virtually any non-interactive application. By handling service-related functionality, it eliminates the need for developers to integrate their applications directly with the Win32 service system, while also enhancing reliability through robust monitoring mechanisms. 
The utility consists of a single executable file and requires a single JSON configuration file.
It is programmed in C++ and is designed to be as independent as possible, while remaining easy to integrate into your software.

## How it works

**SvcWatchDog** integrates seamlessly with the Windows services system, functioning as a dedicated Windows service. It manages the lifecycle of a configured application, ensuring that it starts and stops in sync with the Windows service. Additionally, it continuously monitors the application's state, **automatically restarting** it if an unexpected termination occurs.
To verify the application's operational status, **SvcWatchDog** can listen for **UDP pings** sent by the application at regular intervals. If a ping is not received within the defined timeout, the watchdog assumes the application has become unresponsive and restarts it — helping to recover from hangs or silent failures that do not result in termination.  

Unlike a full-fledged service manager, **SvcWatchDog** is designed to run only a **single application per instance**. However, **multiple instances** can operate simultaneously, each configured separately with distinct names and configuration files. Each instance runs as an independent Windows service, making it possible to manage multiple applications using **SvcWatchDog**.
Both configuration and service files can be bundled with your software, allowing **SvcWatchDog** to operate discreetly in the background.

Check out the [**NotificationServer**](https://github.com/matjazt/NotificationServer) and
[**SvcWatchDogClientDemo**](https://github.com/matjazt/SvcWatchDogClientDemo) demo projects for a hands-on example of integrating
**SvcWatchDog** with a **C#** or **Python** application. Additionally, take a look at the included 
[**TestService.ps1**](https://github.com/matjazt/SvcWatchDog/blob/main/Scripts/TestService.ps1) file —
a straightforward **PowerShell** script showcasing the same integration.

## Features

- Windows service integration  
- Auto-restart applications  
- Intentional restarts of the application (updates, for example) recognized by its exit code (optional)  
- Support for graceful shutdown  
- Shutdown via REST API, for applications which offer it (optional)  
- Run virtually any application as a Windows service  
- UDP watchdog (health checks)
- Detailed logging
- Fully configurable log delivery by e-mail (SMTP)
- JSON configuration file  

## Download

You can download the precompiled utility (x64) from the **Releases** section of the GitHub repository: <https://github.com/matjazt/SvcWatchDog/releases>

## How to use

Preparation steps:
- Build **SvcWatchDog**.exe from source (see the **Building from source** section) or download binary version (see the **Download** section). 
- Rename it to your desired service name (e.g., *MyService.SvcWatchDog.exe*)  
- Create a configuration file named *MyService.SvcWatchDog.json* in the same directory as the executable. See the **Configuration file** section below.  

Installation steps (**Admin credentials required**):
- Install the service using the command: `MyService.SvcWatchDog.exe -i`. Once the service is installed, the **SvcWatchDog** executable and JSON configuration files must remain in the same folder where they were located during installation. Moving them elsewhere may disrupt functionality.
- Start the service using the command: `net start MyService.SvcWatchDog` or by using the Windows Services management console (services.msc).  
- To stop the service, use the command: `net stop MyService.SvcWatchDog` or the Windows Services management console.  
- To uninstall the service, use the command: `MyService.SvcWatchDog.exe -u`.  

## Configuration file

The configuration file should have the same name as the executable, but with a **.json** extension. It should be placed in the same directory as the executable. The file is in JSON format and contains sections and parameters, described below.  
Please note that if you make a mistake in the JSON syntax, **SvcWatchDog** may not start or may behave unexpectedly. It is recommended to validate the file after each change, simply by running the **SvcWatchDog** executable without any parameters. If the file is not valid, **SvcWatchDog** will print an error message and exit.  

### Example configuration file:  

Please note that parameters prefixed with DISABLED or OPTIONAL are ignored by SvcWatchDog. To enable them, simply
remove the prefix and accompanying space.

```json
{
  "log": {
    "minConsoleLevel": 99,
    "minFileLevel": 0,
    "filePath": "log\\SvcWatchDog.log",
    "maxFileSize": 10000000,
    "maxOldFiles": 3,
    "maxWriteDelay": 500,
    "logThreadId": false,
    "DISABLED email": {
      "someRecipients": {
        "minLogLevel": 2,
        "recipients": [ "janet@example.com", "brad@example.com" ],
        "OPTIONAL subject": "dammit Janet",
        "emailSection": "smtp.gmx",
        "maxDelay": 10,
        "maxLogs": 2000,
        "emailTimeoutOnShutdown": 2000
      },
      "anotherRecipient": {
        "minLogLevel": 2,
        "recipients": [ "riff.raff@example.com" ],
        "subject": "time warp news",
        "emailSection": "smtp.gmail",
        "maxDelay": 10,
        "maxLogs": 2000,
        "emailTimeoutOnShutdown": 2000
      }
    }
  },
  "svcWatchDog": {
    "workDir": "..",
    "args": [
      "powershell.exe",
      "-ExecutionPolicy",
      "Unrestricted",
      "-File",
      "TestService\\TestService.ps1"
    ],
    "usePath": true,
    "autoStart": true,
    "restartDelay": 2000,
    "shutdownTime": 3000,
    "watchdogTimeout": 7000,
    "OPTIONAL intentionalExitCodes": [ 3, 4 ],
    "DISABLED shutdownRest": {
      "method": "POST",
      "url": "http://127.0.0.1:8085/shutdown",
      "headers": [ "X-API-Key: ${REST_SECRET_1}" ],
      "OPTIONAL payloadFile": "TestService\\shutdownPayload.json",
      "secret1": "test service API key",
      "timeout": 5000,
      "verifySsl": true
    }
  },
  "smtp": {
    "gmail": {
      "smtpServerUrl": "smtps://smtp.gmail.com:465",
      "sslFlag": 3,
      "defaultSourceAddress": "riff.raff at gmail.com",
      "username": "riff.raff at gmail.com",
      "password": "riff raff's application passkey",
      "timeout": 10000
    },
    "gmx": {
      "smtpServerUrl": "smtps://mail.gmx.com:465",
      "sslFlag": 3,
      "defaultSourceAddress": "riff raff at gmx.com",
      "username": "riff raff at gmx.com",
      "password": "riff raff's actual account password",
      "timeout": 10000
    }
  },
  "cryptoTools": {
    "OPTIONAL passwordFile": "C:\\Windows\\CryptoToolsPassword.txt"
  }
}
```

### log section parameters:

- **minConsoleLevel**: Minimum log level to be displayed in the console. Possible values are from 0 to 5: verbose, debug, info, warning, error, fatal. Default is 0 (verbose).  
- **minFileLevel**: Minimum log level to be written to the file.  
- **filePath**: Log file path, can be absolute or relative to the **workDir** (see below). Default is empty, which means that logs are not written to file.  
- **maxFileSize**: Maximum size of the log file in bytes. Default 20 MB. Note that **maxFileSize** is a recommendation - files are rotated when they exceed this size, so the actual size may be a bit larger.  
- **maxOldFiles**: Maximum number of old log files to keep. Default is 0, which means that no automatic deletion is performed.  
- **maxWriteDelay**: Maximum delay in milliseconds for writing log messages to the file. Default is 500 ms.  
- **logThreadId**: Set to true if you want to log the thread ID of the thread that generated the log message. Default is false.  

### log.email sections:

To enable email delivery of **SvcWatchDog** logs, you must configure at least one **LoggerEmailPlugin** instance. You can define multiple instances as needed, with each one
configured independently from the rest.

In a typical setup, you likely want to be alerted only when the monitored service crashes or becomes unresponsive. For that purpose,
it's recommended to set minLogLevel to 3 (Warning). This ensures that only warnings and errors are sent via email — so as 
long as the service is operating normally, you won’t receive any messages.

If you’d also like to be notified on service startup or shutdown, consider setting minLogLevel to 1 (Debug). This provides a
broader log capture, excluding only the most frequent entries such as UDP ping notifications. It’s a suitable option for
high-availability or 24/7 monitored environments.

Keep in mind that sending emails during Windows shutdown can be unreliable, as it depends on the state of the networking stack at the time SvcWatchDog
is terminated. Therefore, messages generated during shutdown may not always be delivered.

**LoggerEmailPlugin** section parameters:

- **minLogLevel**: Minimum log level to be sent by email.
- **recipients**: A list of recipient email addresses.
- **subject**: Optional email subject line. If omitted, a default will be generated in the format **service-name@machine-name**, which is typically sufficient for most use cases.
- **emailSection**: Defines the path to the relevant SMTP configuration. Use dot notation to traverse nested JSON levels (e.g., smtp.gmail). A single SMTP section can be shared across multiple **LoggerEmailPlugin** configurations
- **maxDelay**: Specifies the maximum buffering time, in seconds, before logs are sent via email.
Some level of buffering is always applied to avoid generating a separate email for each log entry, which could lead to
excessive email volume. Unless near-instant alerts are needed, a value around 300 seconds (5 minutes) is recommended and
used by default.
- **maxLogs**: - Defines the maximum number of log entries to buffer before triggering an email dispatch. An email is sent as
soon as either this limit is reached or the **maxDelay** threshold is exceeded—whichever comes first. Default value is 1000.
- **emailTimeoutOnShutdown**: Specifies the SMTP timeout (in milliseconds) to be used during application shutdown. Since the shutdown
process is time-sensitive, this value should be shorter than the standard timeout to avoid delays.



### **SvcWatchDog** section parameters:

- **workDir**: Path to the working directory, be it absolute or relative to the **SvcWatchDog** executable. Default is the directory where **SvcWatchDog** executable is located.  
- **args**: List of arguments to use when starting the application, with the first argument being the path or at least the name of the application. Path can be absolute or relative to the working directory.  
- **usePath**: true if you wish to use the PATH environment variable to find the application. Default is false.  
- **autoStart**: true if you wish to start the win32 service automatically when the system boots. Default is false.  
- **restartDelay**: Delay in milliseconds before restarting the application after it has been stopped. Default is 5000 ms.  
- **shutdownTime**: Timeout in milliseconds for the child application to shut down gracefully. Default is 10000 ms.  
- **watchdogTimeout**: The timeout (in milliseconds) for the child application to send a UDP ping packets. The default value is -1, which disables the watchdog functionality. If you keep it this way, your application does not need to send pings.  
If you do enable it, it is **recommended to use a relatively large timeout value**. Otherwise, occasional system overloads, which are common in virtualized environments, may cause your application to be restarted due to delayed pings.  
The default configuration file includes a short watchdogTimeout just to make testing quicker.  
Additionally, the watchdogTimeout should be set to **at least twice the interval** at which your application sends pings.
- **intentionalExitCodes**: Optional list of exit codes which tell that the application stopped intentionally, for example `[ 3, 4 ]`. The application is restarted as usual, but the restart is logged as information and not as a warning. See the **Intentional restart** section below. The default is an empty list, which means that every unexpected termination is logged as a warning.
- **shutdownRest**: Optional section, which makes **SvcWatchDog** call the REST API of the application when the application has to stop. See below.

### **shutdownRest** section parameters:

This optional subsection of the **svcWatchDog** section is intended for applications which can be stopped via their REST API (**Syncthing**, for example). When such an application has to stop, **SvcWatchDog** signals the shutdown event as usual and additionally sends the configured HTTP(S) request. If the section is omitted, no request is sent.

- **url**: The address to call, for example `http://127.0.0.1:8384/rest/system/shutdown`. Only **http** and **https** are supported. It is recommended to use 127.0.0.1 instead of *localhost*.
- **method**: HTTP method (POST, PUT, GET, PATCH, DELETE...). Default is POST.
- **headers**: Optional list of HTTP headers, each of them in the form `Name: value`.
- **payloadFile**: Optional path to the text file which contains the body of the request, be it absolute or relative to the **workDir**. The file is read when **SvcWatchDog** starts. Line endings are sent as LF and the UTF-8 byte order mark (if present) is not sent. If you use it, you most likely have to add the matching header as well (for example `Content-Type: application/json`), because **Curl** declares the body as `application/x-www-form-urlencoded` otherwise.
- **secret1**, **secret2**, **secret3**: Optional secrets (API keys, passwords...). For security reasons, it’s recommended to provide them in encrypted form — refer to the encryption notes below for details. The secrets are referenced by placeholders `${REST_SECRET_1}`, `${REST_SECRET_2}` and `${REST_SECRET_3}`, which can be used in **url**, in **headers** and in the payload file. The placeholders are replaced literally: no encoding or escaping is applied, so a secret used in the URL or in a JSON payload must not contain characters which would have to be encoded there.
- **timeout**: Timeout of the request in milliseconds. Default is 5000. Regardless of this value, **SvcWatchDog** does not wait for the response longer than **shutdownTime**.
- **verifySsl**: Set it to false if the application uses a self-signed HTTPS certificate. Default is true.

The request is sent in the background, once per application run, both when the service is being stopped and when the application is being restarted due to missing UDP pings. Redirects are not followed and the proxy environment variables are ignored.
The response only affects the log: HTTP status 2xx is logged as success and anything else as a warning. The only exception is a connection closed without a response, which is logged as information, because it is to be expected from an application that is stopping. In any case the application is terminated forcibly if it is still running when **shutdownTime** expires.
The secrets are not written to the log in plain text. However, if a secret is configured in plain text, its encrypted version is logged (see the encryption notes below). Unless you configure a **password file**, anyone who can read the log can decrypt it, because the default master password is publicly known. If the section is not valid, an error is logged when **SvcWatchDog** starts and the request is not sent.

### **SMTP** sections:

You can define any number of **SMTP** sections, and their names are entirely up to you — just avoid using duplicate names.
Keep in mind that simply defining an SMTP section doesn't guarantee it will be used. In the case of **SvcWatchDog**,
SMTP sections are only utilized if they're explicitly referenced by logger email plugins.
Section parameters:

 - **smtpServerUrl**: SMTP server address, specified in the format expected by the **Curl** library. Refer to the provided examples and the Curl documentation for further guidance.
 - **sslFlag**: See [**Curl** documentation](https://curl.se/libcurl/c/CURLOPT_USE_SSL.html). Note that the values span from 0 to 3, 0 being **CURLUSESSL_NONE** and 3 being **CURLUSESSL_ALL**.
 - **verifySsl**: Set it to false if the SMTP server uses a self-signed or otherwise untrusted SSL certificate. Default is true, which means that the certificate and the host name in it are verified.
 - **defaultSourceAddress**: The default "From" email address used when sending messages.
 - **username**: Optional SMTP username.
 - **password**: Optional SMTP password. For security reasons, it’s recommended to provide this value in encrypted form — refer to the encryption notes below for details.
 - **timeout**: SMTP delivery timeout in milliseconds.

### **cryptoTools** section parameters:

- **passwordFile**: Specifies the file that contains the master password used to decrypt SMTP credentials and REST secrets. If this parameter is omitted, a default hardcoded password will be applied. For more information, refer to the encryption notes below.

## Application considerations

You can run virtually any non-interactive application as a Windows service using **SvcWatchDog**. The application does not need to be aware of **SvcWatchDog**, but without explicit integration, features like **graceful shutdown** and **UDP ping monitoring** will not be available.
The following sections explain how to implement graceful shutdown and UDP ping monitoring in your application. You are encouraged to explore **TestService.ps1**, a short PowerShell demo script that demonstrates full integration with **SvcWatchDog**.

### Graceful shutdown
To enable graceful shutdown, your application must monitor the global Win32 event created by **SvcWatchDog**. The event name is provided to the application via the `SHUTDOWN_EVENT` environment variable.
When **SvcWatchDog** receives a shutdown command, it signals this event. Your application should detect this signal and terminate cleanly, ensuring proper shutdown procedures are followed.

### Shutdown via REST API
Some applications cannot monitor the shutdown event, but they can be stopped via their REST API. To shut down such an application gracefully, configure the **shutdownRest** section (see above). An example for **Syncthing**:

```json
"shutdownRest": {
  "url": "http://127.0.0.1:8384/rest/system/shutdown",
  "headers": [ "X-API-Key: ${REST_SECRET_1}" ],
  "secret1": "Syncthing API key, plain or encrypted"
}
```

You can try the feature with **TestService.ps1**: append the arguments `"-RestPort", "8085", "-RestApiKey", "test service API key"` to **args** and enable the **shutdownRest** section in the default configuration file. Started this way, the script ignores the shutdown event and stops when it receives the REST request.

### Intentional restart
Some applications occasionally stop on purpose and expect to be started again, typically to complete an update. They usually announce it with a dedicated exit code: **Syncthing**, for example, uses 3 for restarting and 4 for upgrading. By default **SvcWatchDog** logs each such event as a warning, which also triggers an e-mail if you configured it as recommended above. To avoid that, list the exit codes in the **intentionalExitCodes** parameter:

```json
"intentionalExitCodes": [ 3, 4 ]
```

Please note:
- Only the log is affected. The application is started again after **restartDelay** in any case.
- Use only exit codes which the application doesn't use for errors. Avoid exit code 1 in particular, because it usually means an error and it is also reported when the application is killed with **Task Manager**.
- Problems which are not a part of the intentional restart are still logged as warnings. If the UDP watchdog is enabled, the application has to keep sending pings until it exits. If the application can't be started again (because the update is still replacing its executable, for example), a warning is logged and the start is repeated after **restartDelay**, so make the delay long enough.
- Exit codes are decimal numbers, just like in the log. Negative values can be used as well: -1 is the same as 4294967295.

### UDP watchdog
To enable **UDP ping monitoring**, your application must send periodic UDP packets to the **SvcWatchDog** process. **SvcWatchDog** listens for these packets, and if none are received within the specified timeout (configured via **watchdogTimeout**), it automatically restarts the application.
SvcWatchDog provides two **environment variables** to facilitate this:
- `WATCHDOG_PORT`: The UDP port to which the UDP packet should be sent. The destination address must be 127.0.0.1 (**do not** use *localhost* or *::1* etc.).
- `WATCHDOG_SECRET`: A short string that should be sent in the UDP packets to ensure they originate from the intended application.

## Configuration encryption
To enable SMTP support, password-based authentication must be implemented (though some SMTP servers may allow operation without it).
The password should be configured like any other parameter — in the JSON file. While plain text passwords are supported, their use
is discouraged. If **SvcWatchDog** detects a password stored in plain text, it will automatically encrypt it and log
the encrypted version, recommending that you replace the original with the secure version in your configuration file.

If you follow this recommendation, be sure to remove the plain text password from the log files as needed.

In this way, **SvcWatchDog** eliminates the need for a separate encryption tool by proactively guiding you through the process.

The same applies to the secrets of the **shutdownRest** section (**secret1**, **secret2** and **secret3**).

The actual encryption method used is **AES-256/CBC/PKCS7**, compatible with the following openssl command:

`openssl enc -base64 -e -aes-256-cbc -pbkdf2 -nosalt -pass pass:SuperSecretPassword`

While the choice of encryption algorithm is important, the location of the master password
used to encrypt and decrypt the SMTP password plays an even more critical role in overall security.
**SvcWatchDog** offers two options for managing this master password:
- Store it in a dedicated text file (using all ASCII characters in the file), or
- Use the default, hardcoded master password.

Since **SvcWatchDog** is open source, the hardcoded password is publicly accessible — even to those without programming
experience — offering virtually no real protection. For this reason, it's strongly recommended that you configure a **password 
file** (see the `cryptoTools.passwordFile` parameter above).
Doing so helps protect your SMTP credentials in case your JSON configuration file becomes visible to unauthorized
parties — for instance, during a screen-sharing session. It also reduces the sensitivity of backing up the config file,
provided the master password file isn’t included in the same backup.

That said, keep in mind that this encryption approach offers little protection if someone gains direct access to your machine.
While integrating **Windows Credential Manager** could enhance security in this area, support for it is not currently
planned for **SvcWatchDog** in the near future.


## Building from source

**SvcWatchDog** is built with CMake and the Microsoft C++ compiler. The 3rd party libraries (nlohmann/json, libcurl and Botan) are downloaded and compiled by vcpkg. The provided configuration builds the 64-bit version only.

Prerequisites:

- Visual Studio with the *Desktop development with C++* workload. The build was tested with Visual Studio 2026.
- CMake 3.24 or newer. It has to be recent enough to know your Visual Studio version: Visual Studio 2026 requires CMake 4.2 or newer.
- vcpkg (<https://github.com/microsoft/vcpkg>), with the `VCPKG_ROOT` environment variable set to the folder where it is installed.

Run the following commands in the root folder of the repository:

```bat
cmake --preset x64
cmake --build --preset release
```

The first command takes several minutes when it is run for the first time, because vcpkg has to compile the libraries. The executable is created in the `build\Release` folder, together with a copy of `SvcWatchDog.json`. Use the `debug` preset instead of `release` to get a debug build in `build\Debug`.

The repository also contains a configuration for Visual Studio Code with the *CMake Tools* and *C/C++* extensions: open the folder, select the `x64` configure preset and build.

The script `Scripts\pack.bat` rebuilds the release version and assembles the distribution package in the `dist` folder. It has to be started from the `Scripts` folder.

## 3rd party libraries and code  

- Windows service integration is based on PJ Naughter's **CNTService** class, which is a wrapper around the Windows Service API. You can find more information about it here:  
<http://www.naughter.com/serv.html>  
Fragments of CNTService code were used with explicit permission by the author. Thank you!  
This disclaimer is also included in the file [LICENSE-CNTService](LICENSE-CNTService).  

- nlohmann/json library is being used for JSON parsing. You can find more information about it here:  
<https://github.com/nlohmann/json>  
<https://json.nlohmann.me/>  
Thanks to Niels Lohmann and contributors!  
The disclaimer for this library is included in file [LICENSE-jsonhpp](LICENSE-jsonhpp).

- libcurl (<https://curl.se/libcurl/>) is being used for SMTP email delivery and REST calls. Thanks to Daniel Stenberg and contributors!
The disclaimer for this library is included in file [LICENSE-libcurl](LICENSE-libcurl).

- Botan library (<https://botan.randombit.net/>) is being used for encryption and decryption purposes. Thanks to authors and contributors!

- PicoSHA2 library (<https://github.com/okdshin/PicoSHA2>) is being used by the JsonProtector library (which is not used 
in SvcWatchDog at the moment). Thanks to okdshin! 

## False Positive Detection by ESET Internet Security
When building **SvcWatchDog**, some users may encounter a false positive warning from ESET Internet Security, identifying
the executable as **Win64/GenKryptik.HKHZ**. This issue appears to be triggered by the inclusion of **libcurl**, 
which **SvcWatchDog** uses for secure email delivery via SMTP.
Please be assured that **SvcWatchDog** contains no malicious code. It is a clean, open source utility, and you are welcome
to inspect the source yourself to verify its integrity.
A report has been submitted to ESET for whitelisting this detection. In the meantime, you may consider
excluding the build directory from real-time antivirus scans.

## Competition
There are several alternatives to **SvcWatchDog** available, including:
- https://github.com/luisperezphd/RunAsService
- https://nssm.cc
- https://github.com/kflu/serman
- https://github.com/winsw/winsw
- https://sysprogs.com/legacy/tools/srvman/

Each of these projects is a bit different, so you may want to explore them to find the one that best fits your needs.

## Contact

If you have any questions about the utility, I encourage you to [open an issue on GitHub](https://github.com/matjazt/SvcWatchDog/issues). Please provide a detailed description of your request, problem, or inquiry, and be sure to include the SvcWatchDog **version** you are using for better context.
In case you would like to contact me directly, you can do so at: mt.dev[at]gmx.com .
