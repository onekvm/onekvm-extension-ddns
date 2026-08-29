#include <json-c/json.h>

#include <fcntl.h>
#include <sys/stat.h>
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
                         "/data/onekvm/extensions/ddns");
}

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
  std::vector<char> buffer(4096);
  const ssize_t length =
      readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
  if (length <= 0)
    return "bin/" + std::string(name);
  buffer[static_cast<std::size_t>(length)] = '\0';
  return (std::filesystem::path(buffer.data()).parent_path() / name).string();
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

bool WriteSecret(const std::string &path, const std::string &data,
                 std::string &error) {
  const int fd =
      open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
  if (fd < 0) {
    error = "open " + path + ": " + std::strerror(errno);
    return false;
  }
  std::string_view remaining(data);
  while (!remaining.empty()) {
    const ssize_t written = write(fd, remaining.data(), remaining.size());
    if (written < 0 && errno == EINTR)
      continue;
    if (written <= 0) {
      error = "write " + path + ": " + std::strerror(errno);
      close(fd);
      return false;
    }
    remaining.remove_prefix(static_cast<std::size_t>(written));
  }
  if (close(fd) != 0) {
    error = "close " + path + ": " + std::strerror(errno);
    return false;
  }
  return true;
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
      OptionalInt(root, "interval_seconds", settings.interval_seconds);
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

bool Ready(const Settings &settings) {
  return settings.service_enabled && !settings.dns_secret.empty() &&
         !settings.domains.empty() &&
         (settings.ipv4_enable || settings.ipv6_enable);
}

void PrintStatus(const Settings &settings) {
  json_object *response = json_object_new_object();
  json_object_object_add(response, "ready",
                         json_object_new_boolean(Ready(settings)));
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
  json_object *plan = json_object_new_object();
  json_object_object_add(plan, "actions", json_object_new_array());
  json_object_object_add(plan, "response", response);
  std::cout << json_object_to_json_string_ext(plan, JSON_C_TO_STRING_PLAIN)
            << '\n'
            << std::flush;
  json_object_put(plan);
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

int Start(const Settings &settings, const std::string &data, std::string &error) {
  std::string yaml = "notallowwanaccess: true\nlang: zh\ndnsconf:\n  - name: onekvm\n";
  yaml += "    ipv4:\n      enable: " +
          std::string(settings.ipv4_enable ? "true" : "false") + "\n";
  yaml += "      gettype: url\n";
  yaml += "      url: https://4.ipw.cn,https://ip.3322.net,https://myip.ipip.net\n";
  yaml += "      domains:\n";
  const auto domains = SplitDomains(settings.domains);
  if (domains.empty()) {
    error = "no DDNS domains configured";
    return 1;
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
  const std::string config_path = data + "/ddns-go.yaml";
  if (!WriteSecret(config_path, yaml, error))
    return 1;
  Exec({Executable("ddns-go"), "-noweb", "-c", config_path, "-f",
        std::to_string(settings.interval_seconds)});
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
    if (method != "status") {
      error = "unknown public method " + method;
      return false;
    }
    Settings settings;
    if (!LoadSettings(true, settings, error))
      return false;
    PrintStatus(settings);
    return true;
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
  std::error_code filesystem_error;
  std::filesystem::create_directories(data, filesystem_error);
  if (filesystem_error) {
    error = "create data directory: " + filesystem_error.message();
    return 1;
  }
  if (chmod(data.c_str(), 0750) != 0) {
    error = "set data directory permissions: " +
            std::string(std::strerror(errno));
    return 1;
  }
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
    result = LoadSettings(true, settings, error) ? 0 : 1;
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
