(() => {
  const runtime = window.OneKVMPluginUI.v1
  const { computed, defineComponent, h, onBeforeUnmount, onMounted, ref } = runtime.vue
  const { NAlert, NButton, NInput, NInputNumber, NSelect, NSpin, NSwitch, NTag, useMessage } = runtime.naive
  const labels = runtime.i18n.createMessages({
    'zh-TW': { title: '動態 DNS', description: '用 ddns-go 把域名解析到本機。設定都在本頁。', status: '連線狀態', ready: '已設定，等待更新', missing: '尚未填寫密鑰或域名', none: '未設定', provider: '服務商', domains: '域名', interval: '間隔', ipv4: 'IPv4', ipv6: 'IPv6', settings: '更新設定', enabled: '啟用動態 DNS', dnsId: '訪問 ID', dnsIdHint: 'Cloudflare Token 模式可留空；阿里雲填 AccessKey ID，DNSPod 填 ID。', dnsSecret: '訪問密鑰', domainsHint: '多個域名用逗號分隔，例如 kvm.example.com', intervalSeconds: '檢查間隔（秒）', save: '儲存設定', saved: '動態 DNS 設定已儲存。', refresh: '重新整理', on: '開', off: '關' },
    zh: { title: '动态 DNS', description: '用 ddns-go 把域名解析到本机。设置都在本页。', status: '连接状态', ready: '已配置，等待更新', missing: '尚未填写密钥或域名', none: '未设置', provider: '服务商', domains: '域名', interval: '间隔', ipv4: 'IPv4', ipv6: 'IPv6', settings: '更新设置', enabled: '启用动态 DNS', dnsId: '访问 ID', dnsIdHint: 'Cloudflare Token 模式可留空；阿里云填 AccessKey ID，DNSPod 填 ID。', dnsSecret: '访问密钥', domainsHint: '多个域名用逗号分隔，例如 kvm.example.com', intervalSeconds: '检查间隔（秒）', save: '保存设置', saved: '动态 DNS 设置已保存。', refresh: '刷新', on: '开', off: '关' },
    en: { title: 'Dynamic DNS', description: 'Point a domain at this device with ddns-go. Configure everything here.', status: 'Connection status', ready: 'Configured, waiting to update', missing: 'Secret or domain is missing', none: 'Not set', provider: 'Provider', domains: 'Domains', interval: 'Interval', ipv4: 'IPv4', ipv6: 'IPv6', settings: 'Update settings', enabled: 'Enable dynamic DNS', dnsId: 'Access ID', dnsIdHint: 'Leave empty for a Cloudflare API token. Use AccessKey ID for Aliyun or the numeric ID for DNSPod.', dnsSecret: 'Access secret', domainsHint: 'Comma-separated hostnames, for example kvm.example.com', intervalSeconds: 'Check interval (seconds)', save: 'Save settings', saved: 'Dynamic DNS settings saved.', refresh: 'Refresh', on: 'On', off: 'Off' },
  })
  const providerOptions = [
    { label: 'Cloudflare', value: 'cloudflare' },
    { label: 'Aliyun DNS', value: 'alidns' },
    { label: 'DNSPod', value: 'dnspod' },
    { label: 'Tencent Cloud', value: 'tencentcloud' },
    { label: 'Huawei Cloud', value: 'huaweicloud' },
    { label: 'Callback', value: 'callback' },
  ]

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
      const status = ref({ ready: false, provider: '', domains: '', ipv4Enable: true, ipv6Enable: false, intervalSeconds: 300 })
      const loading = ref(false)
      const busy = ref('')
      const error = ref('')
      const saved = ref('')
      const message = useMessage()
      let timer = null

      const snapshot = () => JSON.stringify([serviceEnabled.value, provider.value, dnsId.value, dnsSecret.value, domains.value, ipv4Enable.value, ipv6Enable.value, intervalSeconds.value])
      saved.value = snapshot()
      const dirty = computed(() => snapshot() !== saved.value)
      const valid = computed(() => dnsId.value.length <= 4096 && dnsSecret.value.length <= 4096 && domains.value.length <= 1024 &&
        Number.isInteger(intervalSeconds.value) && intervalSeconds.value >= 30 && intervalSeconds.value <= 86400)

      const unregister = props.host.registerSettings({
        dirty, valid, showHostActions: false,
        collect: () => ({
          service_enabled: serviceEnabled.value, provider: provider.value, dns_id: dnsId.value, dns_secret: dnsSecret.value,
          domains: domains.value, ipv4_enable: ipv4Enable.value, ipv6_enable: ipv6Enable.value, interval_seconds: intervalSeconds.value,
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
          saved.value = snapshot()
        },
      })

      async function refresh(showSpinner = false) {
        if (loading.value) return
        loading.value = true
        if (showSpinner) busy.value = 'refresh'
        try {
          const next = await props.host.invoke('status')
          status.value = next && typeof next === 'object' && next.response ? next.response : (next || status.value)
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

      return () => h('section', { class: 'dd-page' }, [
        h('div', { class: 'dd-heading' }, [
          h('p', labels.description),
          h(NButton, { secondary: true, size: 'small', loading: busy.value === 'refresh', disabled: Boolean(busy.value && busy.value !== 'refresh'), onClick: () => refresh(true) }, { default: () => labels.refresh }),
        ]),
        error.value ? h(NAlert, { type: 'error', showIcon: false }, { default: () => error.value }) : null,
        h(NSpin, { show: loading.value && busy.value === 'refresh' }, { default: () => h('article', { class: 'dd-status' }, [
          h(NTag, { size: 'small', type: status.value.ready ? 'success' : 'warning', bordered: false }, { default: () => status.value.ready ? labels.ready : labels.missing }),
          h('div', { class: 'dd-values' }, [
            valueRow(labels.provider, status.value.provider),
            valueRow(labels.domains, status.value.domains),
            valueRow(labels.ipv4, status.value.ipv4Enable ? labels.on : labels.off),
            valueRow(labels.ipv6, status.value.ipv6Enable ? labels.on : labels.off),
            valueRow(labels.interval, status.value.intervalSeconds ? `${status.value.intervalSeconds}s` : ''),
          ]),
        ]) }),
        h('article', { class: 'dd-settings' }, [
          h('strong', labels.settings),
          h('label', { class: 'dd-switch' }, [h('span', labels.enabled), h(NSwitch, { value: serviceEnabled.value, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { serviceEnabled.value = value } })]),
          h('div', { class: 'dd-grid' }, [
            h('label', [h('span', labels.provider), h(NSelect, { value: provider.value, options: providerOptions, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { provider.value = value } })]),
            h('label', [h('span', labels.intervalSeconds), h(NInputNumber, { value: intervalSeconds.value, min: 30, max: 86400, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { intervalSeconds.value = value ?? 300 } })]),
            h('label', { class: 'dd-span' }, [h('span', labels.domains), h(NInput, { value: domains.value, maxlength: 1024, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { domains.value = value } }), h('small', labels.domainsHint)]),
            h('label', [h('span', labels.dnsId), h(NInput, { value: dnsId.value, placeholder: ' ', maxlength: 4096, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { dnsId.value = value } }), h('small', labels.dnsIdHint)]),
            h('label', [h('span', labels.dnsSecret), h(NInput, { value: dnsSecret.value, type: 'password', showPasswordOn: 'click', maxlength: 4096, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { dnsSecret.value = value } })]),
            h('label', { class: 'dd-switch' }, [h('span', labels.ipv4), h(NSwitch, { value: ipv4Enable.value, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { ipv4Enable.value = value } })]),
            h('label', { class: 'dd-switch' }, [h('span', labels.ipv6), h(NSwitch, { value: ipv6Enable.value, disabled: Boolean(busy.value), 'onUpdate:value': (value) => { ipv6Enable.value = value } })]),
          ]),
          h('div', { class: 'dd-save' }, [h(NButton, { type: 'primary', loading: busy.value === 'save', disabled: !dirty.value || !valid.value || Boolean(busy.value && busy.value !== 'save'), onClick: saveSettings }, { default: () => labels.save })]),
        ]),
      ])
    },
  })

  runtime.register('ddns', {
    apiVersion: 1,
    component: Page,
    styles: [`
      .dd-page { display: grid; gap: 10px; }
      .dd-heading { display: flex; align-items: center; justify-content: space-between; gap: 12px; }
      .dd-heading p { margin: 0; color: var(--n-text-color-3, #888); font-size: 13px; line-height: 1.4; }
      .dd-status { display: flex; flex-wrap: wrap; align-items: center; gap: 8px 16px; min-height: 36px; padding: 6px 12px; border: 1px solid var(--n-border-color, #444); border-radius: 6px; }
      .dd-settings { display: grid; gap: 12px; padding: 14px; border: 1px solid var(--n-border-color, #444); border-radius: 8px; }
      .dd-values { display: flex; flex-wrap: wrap; align-items: baseline; gap: 6px 18px; }
      .dd-grid { display: grid; grid-template-columns: minmax(0, 1fr); gap: 13px; }
      .dd-value { display: inline-flex; align-items: baseline; gap: 6px; min-width: 0; }
      .dd-settings > label, .dd-grid > label { display: grid; gap: 7px; min-width: 0; }
      .dd-settings > label.dd-switch, .dd-grid > label.dd-switch { display: flex; align-items: center; justify-content: space-between; gap: 12px; }
      .dd-value code { overflow-wrap: anywhere; color: var(--n-text-color-1, #e5e7eb); font-family: var(--onekvm-font-mono, ui-monospace, "SFMono-Regular", Menlo, Monaco, Consolas, "Liberation Mono", monospace); font-size: 13px; font-feature-settings: "tnum" 1, "zero" 1; font-variant-numeric: tabular-nums slashed-zero; font-weight: 500; line-height: 1.5; }
      .dd-value small, .dd-settings small, .dd-muted { color: var(--n-text-color-3, #888); }
      .dd-switch { display: flex; align-items: center; justify-content: space-between; gap: 12px; }
      .dd-save { display: flex; justify-content: flex-end; }
      @media (min-width: 720px) { .dd-grid { grid-template-columns: repeat(2, minmax(0, 1fr)); } .dd-span { grid-column: 1 / -1; } }
      @media (max-width: 719px) { .dd-values { grid-template-columns: 1fr; } .dd-heading { flex-direction: column; } }
    `],
  })
})()
