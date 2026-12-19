# Optional REST mode: if RestPort is specified, the script behaves like an application which knows nothing about SvcWatchDog's
# shutdown event and can only be stopped via its REST API, by POST http://127.0.0.1:<RestPort>/shutdown with the HTTP header
# X-API-Key: <RestApiKey>. See the shutdownRest section of the SvcWatchDog configuration file.
param(
    [int]$RestPort = 0,
    [string]$RestApiKey = ""
)

filter Logger {"$(Get-Date -Format G): $_" | Out-File -Append "TestService.log"}


# Get the UDP packet details from environment variables
$watchdogSecret = $env:WATCHDOG_SECRET
$watchdogPort = $env:WATCHDOG_PORT
if (-not $watchdogSecret -or -not $watchdogPort) {
    "WATCHDOG_SECRET or WATCHDOG_PORT environment variable is not set. Continuing without watchdog." | Logger
}
else {
    $port = [int]$watchdogPort
    "sending UDP ping packets to 127.0.0.1:'$watchdogPort'..."  | Logger
    
}

# Create a UDP client
$udpClient = New-Object System.Net.Sockets.UdpClient

# Get the event name from the environment variable SHUTDOWN_EVENT
$shutdownEventName = $env:SHUTDOWN_EVENT
if ($shutdownEventName) {
    "Monitoring the Win32 event named '$shutdownEventName'..."  | Logger
    # Open the Win32 event
    try {
        $eventHandle = [System.Threading.EventWaitHandle]::OpenExisting($shutdownEventName)
    } catch {
        "Failed to open the event '$shutdownEventName'. Please ensure it exists. Exiting." | Logger
        exit 1
    }
}
else {
    "SHUTDOWN_EVENT environment variable not set, continuing forever."  | Logger
}

if ($RestPort -gt 0) {
    $listener = New-Object System.Net.HttpListener
    $listener.Prefixes.Add("http://127.0.0.1:$RestPort/")
    $listener.Start()
    $pendingRequest = $listener.GetContextAsync()
    "REST mode: ignoring the shutdown event, waiting for POST http://127.0.0.1:$RestPort/shutdown instead..." | Logger
}

$interval = 3
 
while ($true) {
    if ($listener) {
        # REST mode: wait for a request, timeout after $interval seconds
        if ($pendingRequest.Wait($interval * 1000)) {
            $context = $pendingRequest.Result
            $accepted = $context.Request.HttpMethod -eq "POST" -and $context.Request.Url.AbsolutePath -eq "/shutdown" -and
                (-not $RestApiKey -or $context.Request.Headers["X-API-Key"] -eq $RestApiKey)
            $context.Response.StatusCode = if ($accepted) { 200 } else { 403 }
            $context.Response.Close()
            if ($accepted) {
                "Shutdown requested via REST API. Exiting the loop." | Logger
                break
            }
            "Rejected the request $($context.Request.HttpMethod) $($context.Request.Url.AbsolutePath)." | Logger
            $pendingRequest = $listener.GetContextAsync()
        }
    }
    elseif (-not $shutdownEventName) {
        Start-Sleep -Seconds $interval
    }
    # else wait for the event to be signaled, timeout after 10 seconds
    elseif ($eventHandle.WaitOne($interval * 1000)) {
        "Event '$shutdownEventName' was signaled. Exiting the loop." | Logger
        break
    }

    # Test case: increase interval so it gradually becomes too long so the watchdog restarts the service
    # $interval += 1

    # Write to the log file
    "working hard" | Logger

    if ($watchdogSecret -and $watchdogPort) 
    {
        # Send the UDP packet
        $data = [System.Text.Encoding]::UTF8.GetBytes($watchdogSecret)
        $udpClient.Send($data, $data.Length, "127.0.0.1", $port) | Out-Null
    }
}

# Dispose the UDP client
$udpClient.Close()

if ($listener) {
    $listener.Stop()
}

"Script execution completed." | Logger