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

#ifndef _RESTCLIENT_H_
#define _RESTCLIENT_H_

#include <JsonConfig/JsonConfig.h>

/**
 * @brief RestClient performs a single, preconfigured HTTP(S) request, for example to ask an application to shut down via its REST API.
 *
 * Method, URL, headers and payload file are read from the configuration. The URL, the headers and the payload can contain the placeholders
 * ${REST_SECRET_1}, ${REST_SECRET_2} and ${REST_SECRET_3}, which are replaced with the (possibly encrypted) configuration parameters
 * secret1, secret2 and secret3. The replacement is literal - no encoding or escaping is applied.
 */
class RestClient
{
   public:
    RestClient() noexcept;
    ~RestClient();

    // prevent copying and assignment
    DELETE_COPY_AND_ASSIGNMENT(RestClient);

    // Reads and checks the configuration. Returns false if the section is missing or invalid - Call() does nothing in such case.
    bool Configure(JsonConfig& cfg, const std::string& section);
    bool IsConfigured() const noexcept;

    // Performs the request and returns true if the server replied with HTTP status 2xx. The method doesn't change the object, so it
    // can be called from any thread once the object is configured.
    // maxTimeout: if positive, it limits the configured timeout (milliseconds).
    // disconnectExpected: set it if the request is supposed to stop the server, which means the connection might get closed without a
    // response - this isn't reported as a problem then.
    bool Call(int maxTimeout = 0, bool disconnectExpected = false) const;

   private:
    bool m_configured;
    std::string m_method;
    std::string m_urlTemplate;  // URL as configured, with placeholders - unlike m_url, it can be logged
    std::string m_url;
    std::vector<std::string> m_headers;
    std::string m_payload;
    std::vector<std::string> m_secrets;
    bool m_verifySsl;  // whether to verify the server's SSL certificate - see CURLOPT_SSL_VERIFYPEER and CURLOPT_SSL_VERIFYHOST options in
                       // libcurl
    int m_timeout;     // in milliseconds
};

#endif
