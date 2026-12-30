// 使用浏览器实际运行的语言脚本验证界面语言、动态消息和设备语言的边界。
const assert = require("node:assert/strict");
// 文件读取和路径解析用于定位页面模板及共用脚本。
const fs = require("node:fs"), path = require("node:path");
// 每次用独立上下文模拟一个标签页，防止语言选择互相影响。
const vm = require("node:vm");
// 页面资源的位置相对脚本固定。
const dir = path.resolve(__dirname, "../runtime/src/main/resources/dev/apksim/serve");
// 与 Serve 一样把脚本插入两个页面，检查语法及变量名冲突。
const language = fs.readFileSync(path.join(dir, "language.js"), "utf8");
for (const file of ["serve.html", "compare.html"]) {
  // 提取页面的第一个内联脚本。
  const page = fs.readFileSync(path.join(dir, file), "utf8").split("<script>")[1].split("</script>")[0];
  assert(page.includes("/*apksim:language*/"));
  new vm.Script(page.replace("/*apksim:language*/", language));
}

// 只模拟初始化会访问的节点。真实应用数据在这一步之后才加入页面。
function tab(languages, query = "", languageTag = languages?.[0]) {
  // 初始按钮文字和语言输入框的提示来自英文模板。
  const button = {data: "Start", parentElement: {matches: () => false}};
  // 读屏标签、输入提示和按钮标题都是普通属性。
  const attrs = {title: "Back (Esc)", "aria-label": "Device", placeholder: "Locale, e.g. fr-FR"};
  // 简化的 DOM 只遍历一次按钮，属性查询共用同一元素。
  const document = {
    documentElement: {lang: "en"},
    createTreeWalker: () => ({nextNode() { if (!this.currentNode) return this.currentNode = button; }}),
    querySelectorAll: () => [{getAttribute: key => attrs[key], setAttribute: (key, value) => attrs[key] = value}],
  };
  // 读取脚本实际使用的语言与本地化函数。
  return vm.runInNewContext(language + "\n({button, attrs, lang:document.documentElement.lang, tr, sessionMessage, deviceLabel})",
    {params: new URLSearchParams(query), navigator: {languages, language: languageTag}, document, NodeFilter: {SHOW_TEXT: 4}, button, attrs});
}

// 中文页面不受 APK 的法语设置影响，应用名和未知诊断原样保留。
const zh = tab(["fr", "zh-Hans-CN", "en"], "locale=fr-FR");
assert.equal(zh.lang, "zh-CN");
assert.equal(zh.button.data, "启动");
assert.equal(zh.attrs.title, "返回（Esc）");
assert.equal(zh.attrs["aria-label"], "设备");
assert(zh.attrs.placeholder.includes("zh-CN"));
assert.equal(zh.tr("Start again"), "重新启动");
assert.equal(zh.tr("Show requests"), "查看请求");
assert.equal(zh.deviceLabel("phone"), "手机");
assert.equal(zh.deviceLabel("custom"), "custom");
assert.equal(zh.sessionMessage("launching Start.apk", "…"), "正在启动 Start.apk…");
assert.match(zh.sessionMessage("all 3 sessions are in use: try again in a minute"), /3 个会话/);
assert.equal(zh.sessionMessage("custom error"), "custom error");
assert.equal(zh.sessionMessage("the app exited (status 0)", "."), "应用已退出（状态码 0）。");
assert.equal(zh.sessionMessage("the app exited (status 10): uncaught exception java.lang.UnsatisfiedLinkError: libelfloader.dylib"),
  "应用已退出（状态码 10），未捕获的异常：java.lang.UnsatisfiedLinkError: libelfloader.dylib");
assert.equal(tab(undefined, "", "zh-TW").lang, "zh-CN");
assert.equal(tab(["en"], "lang=zh").lang, "zh-CN");
assert.equal(tab(["zh"], "lang=en").lang, "en");
assert.equal(tab(["en", "zh"], "locale=zh-CN").button.data, "Start");
assert.equal(tab(["fr"]).sessionMessage("launching App", "…"), "Launching App…");
assert.equal(tab(["zho"]).lang, "en");
console.log("serve language: ok");
