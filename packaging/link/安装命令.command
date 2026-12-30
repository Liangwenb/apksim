#!/bin/bash
# 仅安装到当前账户，不需要管理员权限。
set -eu
src="$(cd -P "$(dirname "$0")" && pwd)"
dest="$HOME/.local/share/apksim-link-portable"
bin="$HOME/.local/bin"
cmd="$bin/apksim-link"
if [[ -e "$cmd" || -L "$cmd" || -e "$dest" || -L "$dest" ]]; then
  echo "已有 apksim-link 或安装目录，已保留原文件。也可直接双击本目录里的「启动.command」。"
  exit 1
fi
mkdir -p "$bin" "$HOME/.local/share"
temp="$(mktemp -d "$HOME/.local/share/.apksim-link-XXXXXXXX")"
for item in runtime apksim-link choose.applescript; do
  /usr/bin/ditto "$src/$item" "$temp/$item"
done
mv "$temp" "$dest"
cat > "$cmd" <<'WRAPPER'
#!/bin/bash
exec "$HOME/.local/share/apksim-link-portable/apksim-link" "$@"
WRAPPER
chmod 755 "$cmd"
case ":$PATH:" in
  *":$bin:"*) ;;
  *)
    profile="${ZDOTDIR:-$HOME}/.zshrc"
    line='export PATH="$PATH:$HOME/.local/bin"  # apksim-link'
    if ! grep -Fqx "$line" "$profile" 2>/dev/null; then
      printf '\n%s\n' "$line" >> "$profile"
      echo "已将 ~/.local/bin 加入 zsh 的 PATH。"
    fi ;;
esac
echo "安装完成。请打开新的终端窗口，输入 apksim-link。首次启动会让你选择 APK。"
