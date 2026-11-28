#include <json-c/json.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::string_view kExtensionID = "ddns";
constexpr std::string_view kController = "onekvm-ddns-controller";
constexpr std::string_view kServiceName = "ddns_go";
constexpr int kWebPort = 9876;
constexpr std::size_t kLogTailBytes = 64 * 1024;
constexpr std::size_t kLogMaxLines = 200;
constexpr off_t kLogRotateBytes = 256 * 1024;

std::string EnvironmentPath(const char *name, std::string_view fallback) {
  const char *value = std::getenv(name);
  return value != nullptr && *value != '\0' ? value : std::string(fallback);
}

std::string ConfigPath() {
  return EnvironmentPath("ONEKVM_EXTENSION_CONFIG",
                         "/run/onekvm/extensions/ddns") +
         "/config.json";
}

std::string DataPath() {
  return EnvironmentPath("ONEKVM_EXTENSION_DATA",
                         "/data/onekvm/app-data/ddns");
}

std::string RuntimePath() {
  const auto config = std::filesystem::path(ConfigPath()).parent_path();
  return EnvironmentPath("ONEKVM_EXTENSION_SOCKET", (config / "sockets").string()) +
         "/runtime";
}

std::string LogPath() { return RuntimePath() + "/ddns-go.log"; }

bool ReadFile(const std::string &path, bool allow_missing, std::string &data,
              std::string &error) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    if (allow_missing && errno == ENOENT)
      return true;
    error = "open " + path + ": " + std::strerror(errno);
    return false;
  }
  data.assign(std::istreambuf_iterator<char>(input),
              std::istreambuf_iterator<char>());
  if (data.size() > (1U << 20)) {
    error = path + " exceeds 1 MiB";
    return false;
  }
  return true;
}

json_object *ParseJSON(std::string_view input, std::string &error) {
  json_tokener *tokener = json_tokener_new_ex(32);
  if (tokener == nullptr) {
    error = "allocate JSON parser";
    return nullptr;
  }
  json_tokener_set_flags(tokener, JSON_TOKENER_STRICT);
  json_object *value = json_tokener_parse_ex(
      tokener, input.data(), static_cast<int>(input.size()));
  const auto status = json_tokener_get_error(tokener);
  std::size_t end = json_tokener_get_parse_end(tokener);
  json_tokener_free(tokener);
  while (end < input.size() &&
         std::isspace(static_cast<unsigned char>(input[end])))
    ++end;
  if (status != json_tokener_success || value == nullptr ||
      end != input.size()) {
    if (value != nullptr)
      json_object_put(value);
    error = "invalid JSON";
    return nullptr;
  }
  return value;
}

json_object *ReadCinJSON(std::string &error) {
  json_tokener *tokener = json_tokener_new_ex(32);
  if (tokener == nullptr) {
    error = "allocate JSON parser";
    return nullptr;
  }
  json_tokener_set_flags(tokener, JSON_TOKENER_STRICT);
  char buf[4096];
  json_object *value = nullptr;
  json_tokener_error status = json_tokener_continue;
  while (status == json_tokener_continue) {
    std::cin.read(buf, sizeof(buf));
    const std::streamsize n = std::cin.gcount();
    if (n <= 0)
      break;
    value = json_tokener_parse_ex(tokener, buf, static_cast<int>(n));
    status = json_tokener_get_error(tokener);
  }
  json_tokener_free(tokener);
  if (status != json_tokener_success || value == nullptr) {
    if (value != nullptr)
      json_object_put(value);
    error = "invalid JSON";
    return nullptr;
  }
  return value;
}

bool OptionalString(json_object *root, const char *name, std::string &output) {
  json_object *value = nullptr;
  if (!json_object_object_get_ex(root, name, &value))
    return true;
  if (!json_object_is_type(value, json_type_string))
    return false;
  output = json_object_get_string(value);
  return true;
}

bool OptionalBool(json_object *root, const char *name, bool &output) {
  json_object *value = nullptr;
  if (!json_object_object_get_ex(root, name, &value))
    return true;
  if (!json_object_is_type(value, json_type_boolean))
    return false;
  output = json_object_get_boolean(value) != 0;
  return true;
}

bool OptionalInt(json_object *root, const char *name, int &output) {
  json_object *value = nullptr;
  if (!json_object_object_get_ex(root, name, &value))
    return true;
  if (!json_object_is_type(value, json_type_int))
    return false;
  output = json_object_get_int(value);
  return true;
}

std::string Executable(std::string_view name) {
  if (name == "ddns-go")
    return EnvironmentPath("ONEKVM_DDNS_GO", "/usr/bin/ddns-go");
  return std::string(name);
}

[[noreturn]] void Exec(std::vector<std::string> arguments) {
  std::vector<char *> values;
  values.reserve(arguments.size() + 1);
  for (std::string &argument : arguments)
    values.push_back(argument.data());
  values.push_back(nullptr);
  execv(values.front(), values.data());
  std::cerr << kController << ": exec " << arguments.front() << ": "
            << std::strerror(errno) << '\n';
  std::_Exit(127);
}

bool PrepareDirectory(const std::string &path, mode_t mode, std::string &error) {
  std::error_code filesystem_error;
  std::filesystem::create_directories(path, filesystem_error);
  if (filesystem_error) {
    error = "create directory " + path + ": " + filesystem_error.message();
    return false;
  }
  const int fd = open(path.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
  if (fd < 0) {
    error = "open directory " + path + ": " + std::strerror(errno);
    return false;
  }
  struct stat status {};
  const bool ready = fstat(fd, &status) == 0 &&
                     ((status.st_mode & 07777) == mode || fchmod(fd, mode) == 0);
  if (!ready)
    error = "set directory permissions " + path + ": " + std::strerror(errno);
  close(fd);
  return ready;
}

bool WriteSecret(const std::string &path, const std::string &data,
                 std::string &error) {
  struct stat status {};
  if (lstat(path.c_str(), &status) == 0) {
    if (!S_ISREG(status.st_mode)) {
      error = "not a regular file: " + path;
      return false;
    }
    if ((status.st_mode & 07777) == 0600 &&
        status.st_size == static_cast<off_t>(data.size())) {
      std::string existing;
      if (!ReadFile(path, false, existing, error))
        return false;
      if (existing == data)
        return true;
    }
  } else if (errno != ENOENT) {
    error = "inspect " + path + ": " + std::strerror(errno);
    return false;
  }

  std::string temporary = path + ".XXXXXX";
  const int fd = mkostemp(temporary.data(), O_CLOEXEC);
  if (fd < 0) {
    error = "create temporary file for " + path + ": " + std::strerror(errno);
    return false;
  }
  std::string_view remaining(data);
  while (!remaining.empty()) {
    const ssize_t written = write(fd, remaining.data(), remaining.size());
    if (written < 0 && errno == EINTR)
      continue;
    if (written <= 0) {
      error = "write " + path + ": " + std::strerror(errno);
      break;
    }
    remaining.remove_prefix(static_cast<std::size_t>(written));
  }
  const int closed = close(fd);
  if (remaining.empty()) {
    if (closed == 0 && rename(temporary.c_str(), path.c_str()) == 0)
      return true;
    error = "replace " + path + ": " + std::strerror(errno);
  }
  unlink(temporary.c_str());
  return false;
}

std::string EscapeQuoted(std::string_view input) {
  std::string output = "\"";
  for (unsigned char character : input) {
    switch (character) {
    case '\\':
      output += "\\\\";
      break;
    case '"':
      output += "\\\"";
      break;
    case '\n':
      output += "\\n";
      break;
    case '\r':
      output += "\\r";
      break;
    default:
      output.push_back(static_cast<char>(character));
      break;
    }
  }
  output += '"';
  return output;
}

std::string YamlTopLevelRest(const std::string &yaml, std::string_view key) {
  const std::string prefix = std::string(key) + ":";
  std::size_t index = 0;
  while (index < yaml.size()) {
    std::size_t end = yaml.find('\n', index);
    if (end == std::string::npos)
      end = yaml.size();
    std::string_view line(yaml.data() + index, end - index);
    if (!line.empty() && line.back() == '\r')
      line.remove_suffix(1);
    if (line.size() >= prefix.size() &&
        line.substr(0, prefix.size()) == prefix &&
        (line.size() == prefix.size() || line[prefix.size()] == ' ' ||
         line[prefix.size()] == '\t')) {
      // ddns-go emits nested fields and YAML block scalars on indented lines.
      std::size_t value_end = end;
      while (value_end + 1 < yaml.size() &&
             std::string_view(" \t\r\n").find(yaml[value_end + 1]) !=
                 std::string_view::npos) {
        value_end = yaml.find('\n', value_end + 1);
        if (value_end == std::string::npos)
          value_end = yaml.size();
      }
      const auto value_start = index + prefix.size();
      return yaml.substr(value_start, value_end - value_start);
    }
    if (end == yaml.size())
      break;
    index = end + 1;
  }
  return {};
}

void AppendYamlTopLevel(std::string &yaml, std::string_view key,
                         const std::string &rest) {
  if (rest.empty())
    return;
  yaml += std::string(key);
  yaml += ':';
  yaml += rest;
  if (rest.back() != '\n')
    yaml += '\n';
}

std::string LastLines(std::string_view input, std::size_t limit) {
  std::vector<std::string_view> lines;
  std::size_t index = 0;
  while (index < input.size()) {
    const std::size_t end = input.find('\n', index);
    if (end == std::string::npos) {
      lines.push_back(input.substr(index));
      break;
    }
    std::string_view line = input.substr(index, end - index);
    if (!line.empty() && line.back() == '\r')
      line.remove_suffix(1);
    lines.push_back(line);
    index = end + 1;
  }
  if (lines.size() > limit)
    lines.erase(lines.begin(), lines.begin() + (lines.size() - limit));
  std::string output;
  for (std::size_t i = 0; i < lines.size(); ++i) {
    if (i != 0)
      output += '\n';
    output.append(lines[i]);
  }
  return output;
}

bool ReadTail(const std::string &path, std::size_t max_bytes, std::string &data,
              std::string &error) {
  data.clear();
  const int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
  if (fd < 0) {
    if (errno == ENOENT)
      return true;
    error = "open " + path + ": " + std::strerror(errno);
    return false;
  }
  const off_t size = lseek(fd, 0, SEEK_END);
  if (size < 0) {
    error = "seek " + path + ": " + std::strerror(errno);
    close(fd);
    return false;
  }
  off_t start = 0;
  if (static_cast<std::size_t>(size) > max_bytes)
    start = size - static_cast<off_t>(max_bytes);
  if (lseek(fd, start, SEEK_SET) < 0) {
    error = "seek " + path + ": " + std::strerror(errno);
    close(fd);
    return false;
  }
  data.resize(static_cast<std::size_t>(size - start));
  std::size_t got = 0;
  while (got < data.size()) {
    const ssize_t n = read(fd, data.data() + got, data.size() - got);
    if (n < 0 && errno == EINTR)
      continue;
    if (n <= 0)
      break;
    got += static_cast<std::size_t>(n);
  }
  close(fd);
  data.resize(got);
  if (start > 0) {
    const auto newline = data.find('\n');
    if (newline != std::string::npos)
      data.erase(0, newline + 1);
  }
  return true;
}

bool RedirectLogs(const std::string &path, std::string &error) {
  struct stat status {};
  if (stat(path.c_str(), &status) == 0 && status.st_size > kLogRotateBytes &&
      unlink(path.c_str()) != 0 && errno != ENOENT) {
    error = "trim " + path + ": " + std::strerror(errno);
    return false;
  }
  const int fd =
      open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (fd < 0) {
    error = "open " + path + ": " + std::strerror(errno);
    return false;
  }
  if (dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
    error = "redirect logs: " + std::string(std::strerror(errno));
    close(fd);
    return false;
  }
  if (fd != STDOUT_FILENO && fd != STDERR_FILENO)
    close(fd);
  return true;
}

void PrintResponse(json_object *response) {
  json_object *plan = json_object_new_object();
  json_object_object_add(plan, "actions", json_object_new_array());
  json_object_object_add(plan, "response", response);
  std::cout << json_object_to_json_string_ext(plan, JSON_C_TO_STRING_PLAIN)
            << '\n'
            << std::flush;
  json_object_put(plan);
}

void PrintStop() {
  json_object *plan = json_object_new_object();
  json_object *actions = json_object_new_array();
  json_object *remove = json_object_new_object();
  json_object_object_add(remove, "type", json_object_new_string("remove_all"));
  json_object_array_add(actions, remove);
  json_object_object_add(plan, "actions", actions);
  std::cout << json_object_to_json_string_ext(plan, JSON_C_TO_STRING_PLAIN)
            << '\n'
            << std::flush;
  json_object_put(plan);
}

void PrintStart(bool replace) {
  json_object *plan = json_object_new_object();
  json_object *actions = json_object_new_array();
  if (replace) {
    json_object *remove = json_object_new_object();
    json_object_object_add(remove, "type",
                           json_object_new_string("remove_all"));
    json_object_array_add(actions, remove);
  }
  json_object *ensure = json_object_new_object();
  json_object_object_add(ensure, "type", json_object_new_string("ensure"));
  json_object_object_add(ensure, "name",
                         json_object_new_string(kServiceName.data()));
  json_object *command = json_object_new_array();
  const std::string controller_path = "bin/" + std::string(kController);
  json_object_array_add(command,
                        json_object_new_string(controller_path.c_str()));
  json_object_array_add(command, json_object_new_string("--run"));
  json_object_object_add(ensure, "command", command);
  json_object_object_add(ensure, "restart",
                         json_object_new_string("on-failure"));
  json_object_array_add(actions, ensure);
  json_object_object_add(plan, "actions", actions);
  std::cout << json_object_to_json_string_ext(plan, JSON_C_TO_STRING_PLAIN)
            << '\n'
            << std::flush;
  json_object_put(plan);
}

struct Settings {
  bool service_enabled = true;
  std::string provider = "cloudflare";
  std::string dns_id;
  std::string dns_secret;
  std::string domains;
  bool ipv4_enable = true;
  bool ipv6_enable = false;
  int interval_seconds = 300;
  bool web_enable = false;
};

bool ValidProvider(std::string_view value) {
  return value == "alidns" || value == "dnspod" || value == "tencentcloud" ||
         value == "cloudflare" || value == "huaweicloud" || value == "callback";
}

bool LoadSettings(bool allow_missing, Settings &settings, std::string &error) {
  std::string input;
  if (!ReadFile(ConfigPath(), allow_missing, input, error))
    return false;
  if (input.empty())
    return true;
  json_object *root = ParseJSON(input, error);
  if (root == nullptr)
    return false;
  const bool valid =
      json_object_is_type(root, json_type_object) &&
      OptionalBool(root, "service_enabled", settings.service_enabled) &&
      OptionalString(root, "provider", settings.provider) &&
      OptionalString(root, "dns_id", settings.dns_id) &&
      OptionalString(root, "dns_secret", settings.dns_secret) &&
      OptionalString(root, "domains", settings.domains) &&
      OptionalBool(root, "ipv4_enable", settings.ipv4_enable) &&
      OptionalBool(root, "ipv6_enable", settings.ipv6_enable) &&
      OptionalInt(root, "interval_seconds", settings.interval_seconds) &&
      OptionalBool(root, "web_enable", settings.web_enable);
  json_object_put(root);
  if (!valid || !ValidProvider(settings.provider) ||
      settings.dns_id.size() > 4096 || settings.dns_secret.size() > 4096 ||
      settings.domains.size() > 1024 || settings.interval_seconds < 30 ||
      settings.interval_seconds > 86400) {
    error = "invalid DDNS settings";
    return false;
  }
  return true;
}

bool CredentialsReady(const Settings &settings) {
  if (settings.provider == "callback")
    return !settings.dns_id.empty();
  if (settings.provider == "cloudflare")
    return !settings.dns_secret.empty();
  return !settings.dns_id.empty() && !settings.dns_secret.empty();
}

bool Ready(const Settings &settings) {
  return settings.service_enabled && CredentialsReady(settings) &&
         !settings.domains.empty() &&
         (settings.ipv4_enable || settings.ipv6_enable);
}

bool ServiceRunning() {
  // The helper puts its command processes and each supervised service in
  // separate cgroups. Check the executable as well as cgroup membership:
  // the controller may still be preparing files or about to exit.
  constexpr auto service = "ddns_go";
  const auto executable = Executable("ddns-go");
  std::ifstream groups("/proc/self/cgroup");
  std::string line;
  if (!std::getline(groups, line) || line.compare(0, 4, "0::/") != 0)
    return false;
  const std::filesystem::path supervisor = line.substr(4);
  if (supervisor.filename() != "supervisor")
    return false;
  const auto group = "/sys/fs/cgroup" / supervisor.parent_path();
  std::ifstream processes(group / "instances" / service / "cgroup.procs");
  unsigned pid;
  while (processes >> pid) {
    std::error_code error;
    if (std::filesystem::equivalent("/proc/" + std::to_string(pid) + "/exe",
                                    executable, error))
      return true;
  }
  return false;
}

void PrintStatus(const Settings &settings) {
  json_object *response = json_object_new_object();
  json_object_object_add(response, "ready",
                         json_object_new_boolean(Ready(settings)));
  json_object_object_add(response, "running",
                         json_object_new_boolean(Ready(settings) && ServiceRunning()));
  json_object_object_add(response, "serviceEnabled",
                         json_object_new_boolean(settings.service_enabled));
  json_object_object_add(response, "provider",
                         json_object_new_string(settings.provider.c_str()));
  json_object_object_add(response, "domains",
                         json_object_new_string(settings.domains.c_str()));
  json_object_object_add(response, "ipv4Enable",
                         json_object_new_boolean(settings.ipv4_enable));
  json_object_object_add(response, "ipv6Enable",
                         json_object_new_boolean(settings.ipv6_enable));
  json_object_object_add(response, "intervalSeconds",
                         json_object_new_int(settings.interval_seconds));
  json_object_object_add(response, "webEnable",
                         json_object_new_boolean(settings.web_enable));
  json_object_object_add(response, "webPort", json_object_new_int(kWebPort));
  PrintResponse(response);
}

void PrintLogs() {
  std::string data;
  std::string error;
  json_object *response = json_object_new_object();
  if (!ReadTail(LogPath(), kLogTailBytes, data, error) ||
      (data.empty() &&
       !ReadTail(DataPath() + "/ddns-go.log", kLogTailBytes, data, error))) {
    json_object_object_add(response, "text", json_object_new_string(""));
    json_object_object_add(response, "error",
                         json_object_new_string(error.c_str()));
    PrintResponse(response);
    return;
  }
  const std::string text = LastLines(data, kLogMaxLines);
  json_object_object_add(response, "text",
                         json_object_new_string(text.c_str()));
  PrintResponse(response);
}

std::vector<std::string> SplitDomains(const std::string &input) {
  std::vector<std::string> domains;
  std::string current;
  for (char character : input) {
    if (character == ',' || character == '\n' || character == ' ') {
      if (!current.empty()) {
        domains.push_back(current);
        current.clear();
      }
    } else {
      current.push_back(character);
    }
  }
  if (!current.empty())
    domains.push_back(current);
  return domains;
}

bool PrepareConfig(const Settings &settings, const std::string &data,
                   std::string &error) {
  std::string existing;
  const std::string config_path = data + "/ddns-go.yaml";
  struct stat status {};
  if (lstat(config_path.c_str(), &status) == 0 && !S_ISREG(status.st_mode)) {
    error = "not a regular file: " + config_path;
    return false;
  }
  if (!ReadFile(config_path, true, existing, error))
    return false;
  const std::string username = YamlTopLevelRest(existing, "username");
  const std::string password = YamlTopLevelRest(existing, "password");
  const std::string user = YamlTopLevelRest(existing, "user");
  const std::string language = YamlTopLevelRest(existing, "lang");
  const std::string webhook = YamlTopLevelRest(existing, "webhook");
  std::string yaml;
  AppendYamlTopLevel(yaml, "username", username);
  AppendYamlTopLevel(yaml, "password", password);
  AppendYamlTopLevel(yaml, "user", user);
  AppendYamlTopLevel(yaml, "lang", language.empty() ? " zh" : language);
  AppendYamlTopLevel(yaml, "webhook", webhook);
  yaml += "notallowwanaccess: true\ndnsconf:\n  - name: onekvm\n";
  yaml += "    ipv4:\n      enable: " +
          std::string(settings.ipv4_enable ? "true" : "false") + "\n";
  yaml += "      gettype: url\n";
  yaml += "      url: https://4.ipw.cn,https://ip.3322.net,https://myip.ipip.net\n";
  yaml += "      domains:\n";
  const auto domains = SplitDomains(settings.domains);
  if (domains.empty()) {
    error = "no DDNS domains configured";
    return false;
  }
  for (const auto &domain : domains)
    yaml += "        - " + EscapeQuoted(domain) + "\n";
  yaml += "    ipv6:\n      enable: " +
          std::string(settings.ipv6_enable ? "true" : "false") + "\n";
  yaml += "      gettype: url\n";
  yaml += "      url: https://6.ipw.cn,https://v6.ident.me\n";
  yaml += "      domains:\n";
  for (const auto &domain : domains)
    yaml += "        - " + EscapeQuoted(domain) + "\n";
  yaml += "    dns:\n      name: " + settings.provider + "\n";
  yaml += "      id: " + EscapeQuoted(settings.dns_id) + "\n";
  yaml += "      secret: " + EscapeQuoted(settings.dns_secret) + "\n";
  yaml += "    ttl: \"600\"\n";
  return WriteSecret(config_path, yaml, error);
}

int Start(const Settings &settings, const std::string &data, std::string &error) {
  const std::string config_path = data + "/ddns-go.yaml";
  struct stat status {};
  if (lstat(config_path.c_str(), &status) != 0) {
    if (errno != ENOENT) {
      error = "inspect " + config_path + ": " + std::strerror(errno);
      return 1;
    }
    if (!PrepareConfig(settings, data, error))
      return 1;
  } else if (!S_ISREG(status.st_mode) || (status.st_mode & 07777) != 0600) {
    error = "expected a private configuration file: " + config_path;
    return 1;
  }
  if (!PrepareDirectory(RuntimePath(), 0700, error) ||
      !RedirectLogs(LogPath(), error))
    return 1;
  if (setenv("ONEKVM_DDNS_USERDATA_WRITE", "1", 1) != 0) {
    error = "configure userdata transactions: " + std::string(std::strerror(errno));
    return 1;
  }
  std::vector<std::string> arguments = {Executable("ddns-go")};
  if (settings.web_enable) {
    arguments.push_back("-l");
    arguments.push_back(":" + std::to_string(kWebPort));
  } else {
    arguments.push_back("-noweb");
  }
  arguments.push_back("-c");
  arguments.push_back(config_path);
  arguments.push_back("-f");
  arguments.push_back(std::to_string(settings.interval_seconds));
  Exec(arguments);
}

bool Controller(std::string &error) {
  json_object *root = ReadCinJSON(error);
  if (root == nullptr || !json_object_is_type(root, json_type_object)) {
    if (root != nullptr)
      json_object_put(root);
    return false;
  }
  json_object *event_value = nullptr;
  json_object *id_value = nullptr;
  json_object *enabled_value = nullptr;
  const bool valid =
      json_object_object_get_ex(root, "event", &event_value) &&
      json_object_is_type(event_value, json_type_string) &&
      json_object_object_get_ex(root, "extension_id", &id_value) &&
      json_object_is_type(id_value, json_type_string) &&
      json_object_object_get_ex(root, "enabled", &enabled_value) &&
      json_object_is_type(enabled_value, json_type_boolean);
  if (!valid || std::string_view(json_object_get_string(id_value)) !=
                    kExtensionID) {
    json_object_put(root);
    error = "unsupported controller event";
    return false;
  }
  const std::string event = json_object_get_string(event_value);
  const bool enabled = json_object_get_boolean(enabled_value) != 0;
  if (event == "invoke") {
    json_object *method_value = nullptr;
    const bool method_valid =
        json_object_object_get_ex(root, "method", &method_value) &&
        json_object_is_type(method_value, json_type_string);
    const std::string method =
        method_valid ? json_object_get_string(method_value) : "";
    json_object_put(root);
    if (method == "status") {
      Settings settings;
      if (!LoadSettings(true, settings, error))
        return false;
      PrintStatus(settings);
      return true;
    }
    if (method == "logs") {
      PrintLogs();
      return true;
    }
    error = "unknown public method " + method;
    return false;
  }
  json_object_put(root);
  if (event != "enable" && event != "disable" && event != "reconcile" &&
      event != "config_changed") {
    error = "unsupported controller lifecycle event " + event;
    return false;
  }
  Settings settings;
  if (!LoadSettings(true, settings, error))
    return false;
  if (!enabled || event == "disable" || !Ready(settings)) {
    PrintStop();
    return true;
  }
  if (event == "enable" || event == "config_changed") {
    const auto data = DataPath();
    if (!PrepareDirectory(data, 0750, error) ||
        !PrepareConfig(settings, data, error))
      return false;
  }
  PrintStart(event == "config_changed");
  return true;
}

int Run(std::string &error) {
  Settings settings;
  if (!LoadSettings(false, settings, error))
    return 1;
  if (!Ready(settings)) {
    error = "extension is not configured";
    return 1;
  }
  const std::string data = DataPath();
  if (!PrepareDirectory(data, 0750, error))
    return 1;
  return Start(settings, data, error);
}

} // namespace

int main(int argc, char **argv) {
  std::string error;
  int result = 1;
  if (argc == 2 && std::string_view(argv[1]) == "--controller") {
    result = Controller(error) ? 0 : 1;
  } else if (argc == 2 && std::string_view(argv[1]) == "--health") {
    Settings settings;
    if (LoadSettings(true, settings, error)) {
      if (!Ready(settings) || ServiceRunning())
        result = 0;
      else
        error = "ddns-go is not running";
    }
  } else if (argc == 2 && std::string_view(argv[1]) == "--run") {
    result = Run(error);
  } else {
    error = "usage: " + std::string(kController) +
            " [--controller|--health|--run]";
  }
  if (result != 0)
    std::cerr << kController << ": " << error << '\n';
  return result;
}
