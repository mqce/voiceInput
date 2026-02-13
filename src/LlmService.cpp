#include "voiceinput/LlmService.h"

#include <string>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>

#include <nlohmann/json.hpp>

#pragma comment(lib, "winhttp.lib")

namespace voiceinput {
namespace {

using json = nlohmann::json;

std::wstring Utf8ToWide(const std::string& utf8) {
  if (utf8.empty()) {
    return {};
  }
  const int size = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), nullptr, 0);
  std::wstring out(size, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), static_cast<int>(utf8.size()), out.data(), size);
  return out;
}

std::string WideToUtf8(const std::wstring& wide) {
  if (wide.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()),
                                       nullptr, 0, nullptr, nullptr);
  std::string out(size, '\0');
  WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), out.data(), size,
                      nullptr, nullptr);
  return out;
}

std::string ReadResponseBody(HINTERNET request) {
  std::string body;
  DWORD available = 0;
  do {
    if (!WinHttpQueryDataAvailable(request, &available) || available == 0) {
      break;
    }
    std::vector<char> chunk(available);
    DWORD downloaded = 0;
    if (!WinHttpReadData(request, chunk.data(), available, &downloaded)) {
      break;
    }
    body.append(chunk.data(), chunk.data() + downloaded);
  } while (available > 0);
  return body;
}

}  // namespace

LlmService::LlmService(const ApiSettings& settings) : settings_(settings) {}

std::string LlmService::RefineText(const std::string& system_prompt, const std::string& input_text) {
  if (input_text.empty()) {
    return {};
  }
  if (settings_.api_key.empty() || settings_.api_key == "YOUR_API_KEY_HERE") {
    return input_text;
  }

  const std::wstring host = L"generativelanguage.googleapis.com";
  const std::wstring path =
      Utf8ToWide("/v1beta/models/" + settings_.model + ":generateContent?key=" + settings_.api_key);

  json req_body = {
      {"contents",
       {{{"parts", {{{"text", system_prompt + "\n\n" + input_text}}}}}}},
  };
  const std::string req_text = req_body.dump();

  HINTERNET session = WinHttpOpen(L"voiceInput/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (session == nullptr) {
    return input_text;
  }

  HINTERNET connect = WinHttpConnect(session, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
  if (connect == nullptr) {
    WinHttpCloseHandle(session);
    return input_text;
  }

  HINTERNET request =
      WinHttpOpenRequest(connect, L"POST", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                         WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
  if (request == nullptr) {
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return input_text;
  }

  const wchar_t* headers = L"Content-Type: application/json\r\n";
  BOOL ok = WinHttpSendRequest(request, headers, -1L, reinterpret_cast<LPVOID>(const_cast<char*>(req_text.data())),
                               static_cast<DWORD>(req_text.size()), static_cast<DWORD>(req_text.size()), 0);
  if (ok) {
    ok = WinHttpReceiveResponse(request, nullptr);
  }

  std::string result = input_text;
  if (ok) {
    const std::string body = ReadResponseBody(request);
    try {
      const auto parsed = json::parse(body);
      const auto& text = parsed.at("candidates").at(0).at("content").at("parts").at(0).at("text");
      if (text.is_string()) {
        result = text.get<std::string>();
      }
    } catch (...) {
      result = input_text;
    }
  }

  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  return result;
}

}  // namespace voiceinput
