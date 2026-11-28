#!/bin/sh
set -eu
binary=$1
test_root=${TMPDIR:-/tmp}/onekvm-ddns-$$
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
mkdir -p "$test_root/config" "$test_root/data"
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"","domains":"","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
run() { ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" "$binary" --controller; }
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"type":"remove_all"'
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"cf-token","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"name":"ddns_go"'
printf '%s' '{"event":"disable","extension_id":"ddns","enabled":false}' | run | grep -q '"type":"remove_all"'
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"status"}' | run | grep -q '"ready":true'
printf '%s\n' '{"service_enabled":true,"provider":"alidns","dns_id":"","dns_secret":"secret","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"type":"remove_all"'
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"status"}' | run | grep -q '"ready":false'
printf '%s\n' '{"service_enabled":true,"provider":"callback","dns_id":"https://example.com/ddns?ip=#{ip}","dns_secret":"","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"name":"ddns_go"'
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"status"}' | run | grep -q '"ready":true'
printf '%s\n' '{"service_enabled":true,"provider":"callback","dns_id":"","dns_secret":"{\"ip\":\"#{ip}\"}","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"enable","extension_id":"ddns","enabled":true}' | run | grep -q '"type":"remove_all"'
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"cf-token","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300}' >"$test_root/config/config.json"
printf '%s' '{"event":"config_changed","extension_id":"ddns","enabled":true}' | run | grep -q '"name":"ddns_go"'
if ONEKVM_EXTENSION_CONFIG="$test_root/config" "$binary" --health; then
  echo "configured service reported healthy without a client" >&2
  exit 1
fi
mkdir -p "$test_root/bin"
cp "$binary" "$test_root/bin/onekvm-ddns-controller"
cat >"$test_root/bin/ddns-go" <<'EOF'
#!/bin/sh
test "$ONEKVM_DDNS_USERDATA_WRITE" = 1
printf '%s\n' "$@" >"$ONEKVM_EXTENSION_DATA/args"
EOF
chmod 0755 "$test_root/bin/ddns-go"
ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" \
ONEKVM_DDNS_GO="$test_root/bin/ddns-go" \
    "$test_root/bin/onekvm-ddns-controller" --run
grep -q -- "-noweb" "$test_root/data/args"
grep -q 'name: cloudflare' "$test_root/data/ddns-go.yaml"
grep -q 'kvm.example.com' "$test_root/data/ddns-go.yaml"
[ "$(stat -c '%a' "$test_root/data/ddns-go.yaml")" = 600 ]
printf '%s\n' 'username: lab-admin' 'password: hashed-secret' >>"$test_root/data/ddns-go.yaml"
ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" \
ONEKVM_DDNS_GO="$test_root/bin/ddns-go" \
    "$test_root/bin/onekvm-ddns-controller" --run
grep -q 'username: lab-admin' "$test_root/data/ddns-go.yaml"
grep -q 'password: hashed-secret' "$test_root/data/ddns-go.yaml"
sed -i 's/^lang: zh$/lang: en/' "$test_root/data/ddns-go.yaml"
printf '%s\n' 'user:' '    username: web-admin' '    password: web-hash' \
    'webhook:' '    webhookurl: http://127.0.0.1/notify' \
    '    webhookrequestbody: |-' '        line one' '' '        line two' >>"$test_root/data/ddns-go.yaml"
printf '%s' '{"event":"config_changed","extension_id":"ddns","enabled":true}' | run | grep -q '"name":"ddns_go"'
grep -Fxq 'username: lab-admin' "$test_root/data/ddns-go.yaml"
grep -Fxq 'password: hashed-secret' "$test_root/data/ddns-go.yaml"
grep -Fxq '    username: web-admin' "$test_root/data/ddns-go.yaml"
grep -Fxq '    password: web-hash' "$test_root/data/ddns-go.yaml"
grep -Fxq 'lang: en' "$test_root/data/ddns-go.yaml"
grep -Fxq '    webhookurl: http://127.0.0.1/notify' "$test_root/data/ddns-go.yaml"
grep -Fxq '        line two' "$test_root/data/ddns-go.yaml"
printf '%s\n' '{"service_enabled":true,"provider":"cloudflare","dns_id":"","dns_secret":"cf-token","domains":"kvm.example.com","ipv4_enable":true,"ipv6_enable":false,"interval_seconds":300,"web_enable":true}' >"$test_root/config/config.json"
ONEKVM_EXTENSION_CONFIG="$test_root/config" ONEKVM_EXTENSION_DATA="$test_root/data" \
ONEKVM_DDNS_GO="$test_root/bin/ddns-go" \
    "$test_root/bin/onekvm-ddns-controller" --run
grep -q -- "-l" "$test_root/data/args"
grep -q -- ":9876" "$test_root/data/args"
if grep -q -- "-noweb" "$test_root/data/args"; then
  echo "web mode still passed -noweb" >&2
  exit 1
fi
printf '%s\n' 'ddns-go started' 'IPv4 updated' >"$test_root/data/ddns-go.log"
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"logs"}' | run | grep -q 'IPv4 updated'
printf '%s' '{"event":"invoke","extension_id":"ddns","enabled":true,"method":"status"}' | run | grep -q '"webEnable":true'
