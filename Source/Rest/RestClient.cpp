/*
 * MIT License
 *
 * Copyright (c) 2025 Matjaž Terpin (mt.dev@gmx.com)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * ---------------------------------------------------------------------------
 *
 * Official repository: https://github.com/matjazt/SvcWatchDog
 */

#include <curl/curl.h>
#include <Rest/RestClient.h>
#include <Logger/Logger.h>
#include <CryptoTools/CryptoTools.h>

#include <algorithm>

using namespace std;

namespace
{
constexpr string_view PLACEHOLDER_PREFIX = "${REST_SECRET_";
constexpr int SECRET_COUNT = 3;

// the beginning of the response is kept and logged for diagnostic purposes, the rest is ignored
constexpr size_t MAX_KEPT_RESPONSE = 1000;
constexpr size_t MAX_LOGGED_RESPONSE = 300;

// Replaces the placeholders ${REST_SECRET_1}, ${REST_SECRET_2}... with the secrets, literally. Returns false if the text contains an
// invalid placeholder or a placeholder of a secret which is not configured.
bool ReplacePlaceholders(const string& text, const vector<string>& secrets, string& result)
{
    result.clear();
    size_t done = 0;
    for (size_t start = text.find(PLACEHOLDER_PREFIX); start != string::npos; start = text.find(PLACEHOLDER_PREFIX, done))
    {
        // the prefix must be followed by a single digit and the closing brace
        const size_t digit = start + PLACEHOLDER_PREFIX.length();
        const size_t index = (digit + 1 < text.length() && text[digit + 1] == '}') ? (size_t)(text[digit] - '1') : secrets.size();
        if (index >= secrets.size() || secrets[index].empty())
        {
            LOGSTR(Error) << "placeholder " << text.substr(start, PLACEHOLDER_PREFIX.length() + 2)
                          << " is invalid or it refers to a secret which is not configured";
            return false;
        }

        result.append(text, done, start - done);
        result += secrets[index];
        done = digit + 2;
    }
    result.append(text, done);
    return true;
}

// libcurl write callback, which keeps the beginning of the response and ignores the rest
size_t KeepResponse(char* data, size_t size, size_t nmemb, void* userData)
{
    auto* response = static_cast<string*>(userData);
    const size_t length = size * nmemb;
    // the capacity is reserved in advance, so the string doesn't allocate (and throw) here
    response->append(data, min(length, MAX_KEPT_RESPONSE - response->length()));
    return length;
}
}  // namespace

RestClient::RestClient() noexcept : m_configured(false), m_verifySsl(true), m_timeout(5000) {}

RestClient::~RestClient() = default;

bool RestClient::IsConfigured() const noexcept { return m_configured; }

bool RestClient::Configure(JsonConfig& cfg, const string& section)
{
    m_configured = false;
    m_headers.clear();
    m_secrets.clear();

    if (!cfg.GetJson(section))
    {
        // the section is missing, so there's nothing to do
        return false;
    }

    LOGSTR() << "reading configuration from section: " << section;

    m_method = cfg.GetString(section, "method", "POST");
    transform(m_method.begin(), m_method.end(), m_method.begin(), [](unsigned char c) { return (char)toupper(c); });
    LOGSTR() << "method=" << m_method;

    m_urlTemplate = cfg.GetString(section, "url", "");
    LOGSTR() << "url=" << m_urlTemplate;

    m_verifySsl = cfg.GetBool(section, "verifySsl", true);
    LOGSTR() << "verifySsl=" << BOOL2STR(m_verifySsl);

    m_timeout = cfg.GetNumber(section, "timeout", 5000);
    LOGSTR() << "timeout=" << m_timeout;

    for (int i = 1; i <= SECRET_COUNT; i++)
    {
        const string key = "secret" + to_string(i);
        m_secrets.push_back(Crypto.GetPossiblyEncryptedConfigurationString(cfg, section, key, ""));
        LOGSTR() << key << "=" << (m_secrets.back().empty() ? "<none>" : "<non-empty>");
    }

    if (m_method.empty() || !all_of(m_method.begin(), m_method.end(), [](char c) { return c >= 'A' && c <= 'Z'; }) || m_timeout <= 0)
    {
        LOGSTR(Error) << "invalid method or timeout in section: " << section;
        return false;
    }

    const json* headers = cfg.GetJson(section + ".headers");
    if (headers && !(headers->is_array() && all_of(headers->begin(), headers->end(), [](const json& h) { return h.is_string(); })))
    {
        LOGSTR(Error) << "headers must be an array of strings in section: " << section;
        return false;
    }

    for (const string& headerTemplate : cfg.GetStringVector(section, "headers"))
    {
        LOGSTR() << "header: " << headerTemplate;
        string header;
        if (!ReplacePlaceholders(headerTemplate, m_secrets, header))
        {
            return false;
        }
        if (header.empty() || header.find_first_of("\r\n") != string::npos)
        {
            LOGSTR(Error) << "empty and multiline headers are not supported";
            return false;
        }
        m_headers.push_back(header);
    }

    string payloadTemplate;
    const string payloadFile = cfg.GetString(section, "payloadFile", "");
    LOGSTR() << "payloadFile=" << payloadFile;
    if (!payloadFile.empty())
    {
        try
        {
            payloadTemplate = LoadTextFile(payloadFile);
        }
        catch (const exception& e)
        {
            LOGSTR(Error) << "unable to load the payload: " << e.what();
            return false;
        }

        // the UTF-8 byte order mark is not a part of the payload
        if (payloadTemplate.starts_with("\xEF\xBB\xBF"))
        {
            payloadTemplate.erase(0, 3);
        }
        LOGSTR() << "payload length: " << payloadTemplate.length();
    }

    if (!ReplacePlaceholders(m_urlTemplate, m_secrets, m_url) || !ReplacePlaceholders(payloadTemplate, m_secrets, m_payload))
    {
        return false;
    }

    // let libcurl check the URL, so the mistakes are reported immediately and not when the request is needed
    CURLU* url = curl_url();
    char* scheme = nullptr;
    const bool urlValid = url && curl_url_set(url, CURLUPART_URL, m_url.c_str(), 0) == CURLUE_OK &&
                          curl_url_get(url, CURLUPART_SCHEME, &scheme, 0) == CURLUE_OK &&
                          (curl_strequal(scheme, "http") || curl_strequal(scheme, "https"));
    curl_free(scheme);
    curl_url_cleanup(url);
    if (!urlValid)
    {
        LOGSTR(Error) << "url is missing or it is not a valid http(s) URL in section: " << section;
        return false;
    }

    m_configured = true;
    return true;
}

bool RestClient::Call(int maxTimeout, bool disconnectExpected) const
{
    if (!m_configured)
    {
        return false;
    }

    const int timeout = (maxTimeout > 0 && maxTimeout < m_timeout) ? maxTimeout : m_timeout;
    const string request = m_method + " " + m_urlTemplate;
    LOGSTR(Information) << "calling " << request << ", timeout " << timeout << " ms";

    auto curl = curl_easy_init();
    if (!curl)
    {
        LOGSTR(Error) << "failed to initialize curl";
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, m_url.c_str());
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "http,https");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, (long)timeout);

    // Don't wait for the name resolver threads when the request is over, because the caller might be in a hurry (shutting down) and the
    // name resolution can take long. The threads finish on their own shortly afterwards. If the process exits before that, the debug
    // runtime reports their memory as leaked.
    curl_easy_setopt(curl, CURLOPT_QUICK_EXIT, 1L);

    // the request is typically meant for an application on the same machine, so the proxy environment variables are ignored
    curl_easy_setopt(curl, CURLOPT_PROXY, "");

    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, m_verifySsl ? 1L : 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, m_verifySsl ? 2L : 0L);

    if (m_method == "HEAD")
    {
        curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
    }
    else if (!m_payload.empty() || m_method == "POST" || m_method == "PUT" || m_method == "PATCH")
    {
        // these methods are expected to have a body, so we send it even if it is empty (Content-Length: 0)
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, m_payload.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE, (curl_off_t)m_payload.length());
    }
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, m_method.c_str());

    curl_slist* headers = nullptr;
    for (const auto& header : m_headers)
    {
        headers = curl_slist_append(headers, header.c_str());
    }
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    string response;
    response.reserve(MAX_KEPT_RESPONSE);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, KeepResponse);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    const auto res = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    // NOTE: only the generic curl error description is logged, because the detailed one might reveal parts of the URL
    string outcome = status ? "HTTP status " + to_string(status) : "no response";
    if (res != CURLE_OK)
    {
        outcome += ", curl error " + to_string(res) + " (" + curl_easy_strerror(res) + ")";
    }

    const bool success = status >= 200 && status < 300;
    if (success)
    {
        LOGSTR(Information) << request << " succeeded: " << outcome;
    }
    else if (disconnectExpected && status == 0 && (res == CURLE_GOT_NOTHING || res == CURLE_RECV_ERROR))
    {
        LOGSTR(Information) << request << ": the connection was closed before the response arrived, which is fine if the server is "
                            << "stopping: " << outcome;
    }
    else
    {
        LOGSTR(Warning) << request << " failed: " << outcome;
    }

    if (!response.empty())
    {
        // hide the secrets (in case the server echoes them) and the control characters
        for (const string& secret : m_secrets)
        {
            size_t pos = secret.empty() ? string::npos : response.find(secret);
            while (pos != string::npos)
            {
                response.replace(pos, secret.length(), "***");
                pos = response.find(secret, pos + 3);
            }
        }
        if (response.length() > MAX_LOGGED_RESPONSE)
        {
            response.replace(MAX_LOGGED_RESPONSE, string::npos, "...");
        }
        replace_if(response.begin(), response.end(), [](unsigned char c) { return c < ' ' || c == 0x7f; }, ' ');
        LOGSTR() << "response: " << response;
    }

    return success;
}
