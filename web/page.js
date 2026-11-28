(() => {
  const runtime = window.OneKVMPluginUI.v1
  const { computed, defineComponent, h, nextTick, onBeforeUnmount, onMounted, ref } = runtime.vue
  const { NAlert, NButton, NForm, NFormItem, NInput, NInputNumber, NSelect, NSwitch, NTag, useMessage } = runtime.naive
  const labels = runtime.i18n.createMessages({
    'zh-TW': {
      title: '動態 DNS', description: '將域名解析到這台裝置。', status: '連線狀態',
      stopped: '服務未執行', ready: '已設定，等待更新', missing: '尚未填完服務商憑據或域名', none: '未設定',
      provider: '服務商', domains: '域名', interval: '間隔', ipv4: 'IPv4', ipv6: 'IPv6',
      settings: '更新設定', enabled: '啟用動態 DNS', domainsHint: '多個域名用逗號分隔，例如 kvm.example.com',
      intervalSeconds: '檢查間隔（秒）', save: '儲存設定', saved: '動態 DNS 設定已儲存。', refresh: '重新整理', on: '開', off: '關',
      web: 'ddns-go Web 介面', openWeb: '打開',
      webHint: '打開後監聽 9876 連接埠，僅區域網路可存取。第一次打開請在 5 分鐘內設定使用者名稱和密碼。儲存本頁後，DNS 記錄會覆寫 ddns-go Web 介面中的對應設定。',
      logTitle: 'ddns-go 日誌', logEmpty: '暫無日誌',
      providerCloudflare: 'Cloudflare', providerAlidns: '阿里雲', providerDnspod: 'DNSPod',
      providerTencentcloud: '騰訊雲', providerHuaweicloud: '華為雲', providerCallback: '回調',
      id_cloudflare: 'Email', secret_cloudflare: 'Token', hint_cloudflare: '建立令牌時選擇「編輯區域 DNS」範本。',
      id_alidns: 'AccessKey ID', secret_alidns: 'AccessKey Secret', hint_alidns: '使用阿里雲 AccessKey。',
      id_dnspod: 'ID', secret_dnspod: 'Token', hint_dnspod: '使用 DNSPod 的 ID 與 Token。',
      id_tencentcloud: 'SecretId', secret_tencentcloud: 'SecretKey', hint_tencentcloud: '使用騰訊雲 API 金鑰。',
      id_huaweicloud: 'Access Key Id', secret_huaweicloud: 'Secret Access Key', hint_huaweicloud: '使用華為雲存取金鑰。',
      id_callback: 'URL', secret_callback: 'RequestBody', hint_callback: '支援 #{ip}、#{domain}、#{recordType}、#{ttl}。RequestBody 為空則 GET，否則 POST。',
      placeholderCallbackUrl: 'https://example.com/update?ip=#{ip}', placeholderCallbackBody: '可選，留空則發送 GET',
    },
    zh: {
      title: '动态 DNS', description: '将域名解析到这台设备。', status: '连接状态',
      stopped: '服务未运行', ready: '已配置，等待更新', missing: '尚未填完服务商凭据或域名', none: '未设置',
      provider: '服务商', domains: '域名', interval: '间隔', ipv4: 'IPv4', ipv6: 'IPv6',
      settings: '更新设置', enabled: '启用动态 DNS', domainsHint: '多个域名用逗号分隔，例如 kvm.example.com',
      intervalSeconds: '检查间隔（秒）', save: '保存设置', saved: '动态 DNS 设置已保存。', refresh: '刷新', on: '开', off: '关',
      web: 'ddns-go Web 界面', openWeb: '打开',
      webHint: '打开后监听 9876 端口，仅局域网可访问。第一次打开请在 5 分钟内设置用户名和密码。保存本页后，DNS 记录会覆盖 ddns-go Web 界面中的对应设置。',
      logTitle: 'ddns-go 日志', logEmpty: '暂无日志',
      providerCloudflare: 'Cloudflare', providerAlidns: '阿里云', providerDnspod: 'DNSPod',
      providerTencentcloud: '腾讯云', providerHuaweicloud: '华为云', providerCallback: '回调',
      id_cloudflare: 'Email', secret_cloudflare: 'Token', hint_cloudflare: '创建令牌时选择「编辑区域 DNS」模板。',
      id_alidns: 'AccessKey ID', secret_alidns: 'AccessKey Secret', hint_alidns: '使用阿里云 AccessKey。',
      id_dnspod: 'ID', secret_dnspod: 'Token', hint_dnspod: '使用 DNSPod 的 ID 与 Token。',
      id_tencentcloud: 'SecretId', secret_tencentcloud: 'SecretKey', hint_tencentcloud: '使用腾讯云 API 密钥。',
      id_huaweicloud: 'Access Key Id', secret_huaweicloud: 'Secret Access Key', hint_huaweicloud: '使用华为云访问密钥。',
      id_callback: 'URL', secret_callback: 'RequestBody', hint_callback: '支持 #{ip}、#{domain}、#{recordType}、#{ttl}。RequestBody 为空则 GET，否则 POST。',
      placeholderCallbackUrl: 'https://example.com/update?ip=#{ip}', placeholderCallbackBody: '可选，留空则发送 GET',
    },
    en: {
      title: 'Dynamic DNS', description: 'Point a domain at this device.', status: 'Connection status',
      stopped: 'Service is stopped', ready: 'Configured, waiting to update', missing: 'Provider credentials or domain is missing', none: 'Not set',
      provider: 'Provider', domains: 'Domains', interval: 'Interval', ipv4: 'IPv4', ipv6: 'IPv6',
      settings: 'Update settings', enabled: 'Enable dynamic DNS', domainsHint: 'Comma-separated hostnames, for example kvm.example.com',
      intervalSeconds: 'Check interval (seconds)', save: 'Save settings', saved: 'Dynamic DNS settings saved.', refresh: 'Refresh', on: 'On', off: 'Off',
      web: 'ddns-go web UI', openWeb: 'Open',
      webHint: 'Listens on port 9876 on the LAN only. Set a username and password within 5 minutes the first time you open it. Saving this page overwrites DNS records changed in the ddns-go web UI.',
      logTitle: 'ddns-go log', logEmpty: 'No log yet',
      providerCloudflare: 'Cloudflare', providerAlidns: 'Aliyun', providerDnspod: 'DNSPod',
      providerTencentcloud: 'Tencent Cloud', providerHuaweicloud: 'Huawei Cloud', providerCallback: 'Callback',
      id_cloudflare: 'Email', secret_cloudflare: 'Token', hint_cloudflare: 'Create a token with the Edit zone DNS template.',
      id_alidns: 'AccessKey ID', secret_alidns: 'AccessKey Secret', hint_alidns: 'Use an Aliyun AccessKey.',
      id_dnspod: 'ID', secret_dnspod: 'Token', hint_dnspod: 'Use the DNSPod ID and Token.',
      id_tencentcloud: 'SecretId', secret_tencentcloud: 'SecretKey', hint_tencentcloud: 'Use a Tencent Cloud API key.',
      id_huaweicloud: 'Access Key Id', secret_huaweicloud: 'Secret Access Key', hint_huaweicloud: 'Use a Huawei Cloud access key.',
      id_callback: 'URL', secret_callback: 'RequestBody', hint_callback: 'Supports #{ip}, #{domain}, #{recordType}, and #{ttl}. Empty RequestBody sends GET; otherwise POST.',
      placeholderCallbackUrl: 'https://example.com/update?ip=#{ip}', placeholderCallbackBody: 'Optional. Leave empty to send GET',
    },
  })

  const providerFields = {
    cloudflare: { showId: false, showSecret: true, secretKind: 'password', secretSpan: true },
    alidns: { showId: true, showSecret: true, secretKind: 'password' },
    dnspod: { showId: true, showSecret: true, secretKind: 'password' },
    tencentcloud: { showId: true, showSecret: true, secretKind: 'password' },
    huaweicloud: { showId: true, showSecret: true, secretKind: 'password' },
    callback: { showId: true, showSecret: true, secretKind: 'textarea', idSpan: true, secretSpan: true },
  }

  const Page = defineComponent({
    name: 'DdnsPage',
    props: { host: { type: Object, required: true } },
    setup(props) {
      const initial = props.host.extension.value.settings
      const serviceEnabled = ref(initial.service_enabled !== false)
      const provider = ref(String(initial.provider || 'cloudflare'))
      const dnsId = ref(String(initial.dns_id || ''))
      const dnsSecret = ref(String(initial.dns_secret || ''))
      const domains = ref(String(initial.domains || ''))
      const ipv4Enable = ref(initial.ipv4_enable !== false)
      const ipv6Enable = ref(initial.ipv6_enable === true)
      const intervalSeconds = ref(Number(initial.interval_seconds ?? 300))
      const webEnable = ref(initial.web_enable === true)
      const status = ref({ ready: false, provider: '', domains: '', ipv4Enable: true, ipv6Enable: false, intervalSeconds: 300, webEnable: false, webPort: 9876 })
      const logText = ref('')
      const logBox = ref(null)
      const loading = ref(false)
      const busy = ref('')
      const error = ref('')
      const saved = ref('')
      const message = useMessage()
      let timer = null

      const snapshot = () => JSON.stringify([serviceEnabled.value, provider.value, dnsId.value, dnsSecret.value, domains.value, ipv4Enable.value, ipv6Enable.value, intervalSeconds.value, webEnable.value])
      saved.value = snapshot()
      const dirty = computed(() => snapshot() !== saved.value)
      const valid = computed(() => dnsId.value.length <= 4096 && dnsSecret.value.length <= 4096 && domains.value.length <= 1024 &&
        Number.isInteger(intervalSeconds.value) && intervalSeconds.value >= 30 && intervalSeconds.value <= 86400)
      const fields = computed(() => providerFields[provider.value] || providerFields.cloudflare)
      const providerOptions = computed(() => [
        { label: labels.providerCloudflare, value: 'cloudflare' },
        { label: labels.providerAlidns, value: 'alidns' },
        { label: labels.providerDnspod, value: 'dnspod' },
        { label: labels.providerTencentcloud, value: 'tencentcloud' },
        { label: labels.providerHuaweicloud, value: 'huaweicloud' },
        { label: labels.providerCallback, value: 'callback' },
      ])

      const unregister = props.host.registerSettings({
        dirty, valid, showHostActions: false,
        collect: () => ({
          service_enabled: serviceEnabled.value, provider: provider.value, dns_id: dnsId.value, dns_secret: dnsSecret.value,
          domains: domains.value, ipv4_enable: ipv4Enable.value, ipv6_enable: ipv6Enable.value, interval_seconds: intervalSeconds.value,
          web_enable: webEnable.value,
        }),
        reset: (settings) => {
          serviceEnabled.value = settings.service_enabled !== false
          provider.value = String(settings.provider || 'cloudflare')
          dnsId.value = String(settings.dns_id || '')
          dnsSecret.value = String(settings.dns_secret || '')
          domains.value = String(settings.domains || '')
          ipv4Enable.value = settings.ipv4_enable !== false
          ipv6Enable.value = settings.ipv6_enable === true
          intervalSeconds.value = Number(settings.interval_seconds ?? 300)
          webEnable.value = settings.web_enable === true
          saved.value = snapshot()
        },
      })

      function unwrap(result) {
        return result && typeof result === 'object' && result.response ? result.response : result
      }

      function webURL() {
        const port = Number(status.value.webPort || 9876)
        const host = window.location.hostname
        const wrapped = host.includes(':') ? `[${host}]` : host
        return `http://${wrapped}:${port}/`
      }

      const webOpenable = computed(() => webEnable.value && !dirty.value && status.value.webEnable === true && status.value.ready === true)

      function openWeb() {
        if (!webOpenable.value) return
        window.open(webURL(), '_blank', 'noopener,noreferrer')
      }

      async function refresh(showSpinner = false) {
        if (loading.value) return
        loading.value = true
        if (showSpinner) busy.value = 'refresh'
        try {
          const [next, logs] = await Promise.all([
            props.host.invoke('status'),
            props.host.invoke('logs').catch(() => null),
          ])
          status.value = unwrap(next) || status.value
          const log = unwrap(logs)
          if (log && typeof log === 'object' && typeof log.text === 'string') {
            logText.value = log.text
            void nextTick(() => {
              const node = logBox.value
              if (node) node.scrollTop = node.scrollHeight
            })
          }
          error.value = ''
        } catch (reason) {
          error.value = reason instanceof Error ? reason.message : String(reason)
        } finally {
          loading.value = false
          if (busy.value === 'refresh') busy.value = ''
        }
      }

      async function saveSettings() {
        if (!valid.value || busy.value) return
        busy.value = 'save'
        try {
          if (await props.host.saveSettings()) { saved.value = snapshot(); message.success(labels.saved); await refresh() }
        } finally { busy.value = '' }
      }

      onMounted(() => { void refresh(true); timer = window.setInterval(() => { void refresh(false) }, 4000) })
      onBeforeUnmount(() => { unregister(); if (timer !== null) window.clearInterval(timer) })

      const valueRow = (label, value) => h('div', { class: 'dd-value' }, [h('small', label), value ? h('code', value) : h('span', { class: 'dd-muted' }, labels.none)])
      const formItem = (label, control, hint, span) => h('div', { class: span ? 'dd-span' : undefined }, [
        h(NFormItem, { label, showFeedback: false }, {
          default: () => h('div', { class: 'dd-field' }, [
            control,
            hint ? h('p', { class: 'dd-hint' }, hint) : null,
          ]),
        }),
      ])

      return () => {
        const spec = fields.value
        const locked = Boolean(busy.value)
        const idHint = spec.showId && spec.idSpan ? labels[`hint_${provider.value}`] : ''
        const secretHint = spec.showSecret && !spec.showId ? labels[`hint_${provider.value}`] : ''
        const pairHint = spec.showId && spec.showSecret && !spec.idSpan && !spec.secretSpan ? labels[`hint_${provider.value}`] : ''
        return h('section', { class: 'dd-page' }, [
          h('div', { class: 'dd-heading' }, [
            h('p', labels.description),
            h(NButton, { secondary: true, size: 'small', loading: busy.value === 'refresh', disabled: Boolean(busy.value && busy.value !== 'refresh'), onClick: () => refresh(true) }, { default: () => labels.refresh }),
          ]),
          error.value ? h(NAlert, { type: 'error', showIcon: false }, { default: () => error.value }) : null,
          h('article', { class: 'dd-status', 'aria-busy': loading.value ? 'true' : undefined }, [
            h(NTag, { size: 'small', type: status.value.ready ? (status.value.running === false ? 'error' : 'success') : 'warning', bordered: false }, { default: () => status.value.ready ? (status.value.running === false ? labels.stopped : labels.ready) : labels.missing }),
            h('div', { class: 'dd-values' }, [
              valueRow(labels.provider, status.value.provider),
              valueRow(labels.domains, status.value.domains),
              valueRow(labels.ipv4, status.value.ipv4Enable ? labels.on : labels.off),
              valueRow(labels.ipv6, status.value.ipv6Enable ? labels.on : labels.off),
              valueRow(labels.interval, status.value.intervalSeconds ? `${status.value.intervalSeconds}s` : ''),
              valueRow(labels.web, status.value.webEnable ? labels.on : labels.off),
            ]),
          ]),
          h('article', { class: 'dd-settings' }, [
            h('strong', labels.settings),
            h('label', { class: 'dd-switch' }, [h('span', labels.enabled), h(NSwitch, { value: serviceEnabled.value, disabled: locked, 'onUpdate:value': (value) => { serviceEnabled.value = value } })]),
            h('div', { class: 'dd-web' }, [
              h('div', { class: 'dd-switch' }, [
                h('span', labels.web),
                h('div', { class: 'dd-web-actions' }, [
                  h(NButton, { size: 'small', secondary: true, disabled: locked || !webOpenable.value, onClick: openWeb }, { default: () => labels.openWeb }),
                  h(NSwitch, { value: webEnable.value, disabled: locked, 'onUpdate:value': (value) => { webEnable.value = value } }),
                ]),
              ]),
              h('p', { class: 'dd-hint' }, labels.webHint),
            ]),
            h(NForm, { class: 'dd-grid', labelPlacement: 'top', showFeedback: false, showRequireMark: false }, {
              default: () => [
                formItem(labels.provider, h(NSelect, {
                  value: provider.value, options: providerOptions.value, disabled: locked,
                  style: { width: '100%' },
                  'onUpdate:value': (value) => { provider.value = value },
                })),
                formItem(labels.intervalSeconds, h(NInputNumber, {
                  value: intervalSeconds.value, min: 30, max: 86400, disabled: locked, showButton: true,
                  placeholder: ' ', style: { width: '100%' },
                  'onUpdate:value': (value) => { intervalSeconds.value = value ?? 300 },
                })),
                formItem(labels.domains, h(NInput, {
                  value: domains.value, maxlength: 1024, disabled: locked, placeholder: ' ',
                  style: { width: '100%' },
                  'onUpdate:value': (value) => { domains.value = value },
                }), labels.domainsHint, true),
                spec.showId ? formItem(labels[`id_${provider.value}`], h(NInput, {
                  value: dnsId.value, maxlength: 4096, disabled: locked,
                  placeholder: provider.value === 'callback' ? labels.placeholderCallbackUrl : ' ',
                  style: { width: '100%' },
                  'onUpdate:value': (value) => { dnsId.value = value },
                }), idHint, spec.idSpan) : null,
                spec.showSecret ? formItem(labels[`secret_${provider.value}`], h(NInput, {
                  value: dnsSecret.value, maxlength: 4096, disabled: locked,
                  type: spec.secretKind === 'textarea' ? 'textarea' : spec.secretKind === 'password' ? 'password' : 'text',
                  showPasswordOn: spec.secretKind === 'password' ? 'click' : undefined,
                  autosize: spec.secretKind === 'textarea' ? { minRows: 3, maxRows: 8 } : undefined,
                  placeholder: provider.value === 'callback' ? labels.placeholderCallbackBody : ' ',
                  style: { width: '100%' },
                  'onUpdate:value': (value) => { dnsSecret.value = value },
                }), secretHint, spec.secretSpan) : null,
                pairHint ? h('p', { class: 'dd-hint dd-span' }, pairHint) : null,
                h('div', { class: 'dd-span dd-toggles' }, [
                  h('label', { class: 'dd-toggle' }, [h(NSwitch, { value: ipv4Enable.value, disabled: locked, 'onUpdate:value': (value) => { ipv4Enable.value = value } }), h('span', labels.ipv4)]),
                  h('label', { class: 'dd-toggle' }, [h(NSwitch, { value: ipv6Enable.value, disabled: locked, 'onUpdate:value': (value) => { ipv6Enable.value = value } }), h('span', labels.ipv6)]),
                ]),
              ],
            }),
            h('div', { class: 'dd-save' }, [h(NButton, { type: 'primary', loading: busy.value === 'save', disabled: !dirty.value || !valid.value || Boolean(busy.value && busy.value !== 'save'), onClick: saveSettings }, { default: () => labels.save })]),
          ]),
          h('article', { class: 'dd-log' }, [
            h('div', { class: 'dd-log-head' }, [h('strong', labels.logTitle)]),
            h('pre', { class: 'dd-log-body', ref: logBox, role: 'log' }, logText.value || labels.logEmpty),
          ]),
        ])
      }
    },
  })

  runtime.register('ddns', {
    apiVersion: 1,
    component: Page,
    styles: [`
      .dd-page { display: grid; min-width: 0; gap: 12px; }
      .dd-heading { display: flex; min-width: 0; align-items: flex-start; justify-content: space-between; gap: 12px; }
      .dd-heading p { min-width: 0; flex: 1; margin: 0; color: var(--n-text-color-3, #888); font-size: 13px; line-height: 1.45; }
      .dd-heading .n-button { flex: 0 0 auto; }
      .dd-status { display: flex; min-width: 0; flex-wrap: wrap; align-items: center; gap: 8px 16px; min-height: 36px; padding: 8px 12px; border: 1px solid var(--n-border-color, #444); border-radius: 6px; }
      .dd-settings { display: grid; min-width: 0; gap: 12px; padding: 14px; border: 1px solid var(--n-border-color, #444); border-radius: 8px; }
      .dd-values { display: flex; flex-wrap: wrap; align-items: baseline; gap: 6px 18px; }
      .dd-grid { display: grid; grid-template-columns: minmax(0, 1fr); column-gap: 16px; align-items: start; }
      .dd-grid.n-form { display: grid; margin: 0; }
      .dd-grid > * { min-width: 0; align-self: start; }
      .dd-grid .n-form-item, .dd-grid .n-form-item-blank, .dd-field { width: 100%; min-width: 0; }
      .dd-grid .n-form-item { margin-bottom: 4px; --n-feedback-height: 0px; }
      .dd-field { display: grid; align-content: start; gap: 6px; }
      .dd-field .n-input, .dd-field .n-select, .dd-field .n-input-number { width: 100% !important; max-width: 100%; }
      .dd-value { display: inline-flex; align-items: baseline; gap: 6px; min-width: 0; }
      .dd-value code { overflow-wrap: anywhere; color: var(--n-text-color-1, #e5e7eb); font-family: var(--onekvm-font-mono, ui-monospace, "SFMono-Regular", Menlo, Monaco, Consolas, "Liberation Mono", monospace); font-size: 13px; font-feature-settings: "tnum" 1, "zero" 1; font-variant-numeric: tabular-nums slashed-zero; font-weight: 500; line-height: 1.5; }
      .dd-value small, .dd-hint, .dd-muted { margin: 0; color: var(--n-text-color-3, #888); font-size: 12px; line-height: 1.45; }
      .dd-switch, .dd-toggle { display: flex; align-items: center; gap: 10px; }
      .dd-switch { justify-content: space-between; }
      .dd-web { display: grid; gap: 6px; }
      .dd-web-actions { display: flex; align-items: center; gap: 10px; }
      .dd-log { display: grid; gap: 8px; }
      .dd-log-head { display: flex; justify-content: space-between; align-items: baseline; gap: 12px; }
      .dd-log-body { margin: 0; max-height: 280px; overflow: auto; padding: 10px 12px; border-radius: 8px; background: #111; color: #d7ffce; font: 12px/1.45 ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; white-space: pre-wrap; overflow-wrap: anywhere; }
      .dd-toggles { display: flex; flex-wrap: wrap; align-items: center; gap: 8px 24px; min-height: 34px; padding: 6px 0 2px; }
      .dd-save { display: flex; justify-content: flex-end; }
      @media (min-width: 720px) { .dd-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); } .dd-span { grid-column: 1 / -1; } }
      @media (max-width: 719px) { .dd-settings { padding: 12px; } .dd-heading { gap: 10px; } .dd-save .n-button { width: 100%; } }
    `],
  })
})()
