#!/usr/bin/env sh
set -eu

OUT="${1:-build/smoke.out}"
IMG="${2:-build/os.img}"

rm -f "$OUT"

{
  sleep 1
  printf 'help\n'
  printf 'pwd\n'
  printf 'ls\n'
  printf 'mkdir projects\n'
  printf 'cd projects\n'
  printf 'pwd\n'
  printf 'echo kernel-notes > readme.txt\n'
  printf 'cat readme.txt\n'
  printf 'cp readme.txt copy.txt\n'
  printf 'stat copy.txt\n'
  printf 'tree /\n'
  printf 'cd ..\n'
  printf 'rm projects/copy.txt\n'
  printf 'ls projects\n'
  printf 'cat welcome.txt\n'
  printf 'touch demo.txt\n'
  printf 'write demo.txt hello-from-shell\n'
  printf 'cat demo.txt\n'
  printf 'run spinner\n'
  printf 'ps\n'
  printf 'apps\n'
  printf 'exec hello\n'
  printf 'syscall\n'
  printf 'sched\n'
  printf 'sync\n'
  printf 'blk\n'
  printf 'gdt\n'
  printf 'mem\n'
  printf 'ticks\n'
} | timeout 6 qemu-system-i386 \
  -drive "file=$IMG,format=raw,index=0,media=disk" \
  -nographic -monitor none -no-reboot -serial stdio >"$OUT" 2>&1 || rc=$?

rc="${rc:-0}"
if [ "$rc" != "0" ] && [ "$rc" != "124" ]; then
  cat "$OUT"
  exit "$rc"
fi

grep -q "os_proto kernel starting" "$OUT"
grep -q "Type 'help' for commands." "$OUT"
grep -q "welcome.txt" "$OUT"
grep -q "/projects" "$OUT"
grep -q "kernel-notes" "$OUT"
grep -q "file copy.txt size=12" "$OUT"
grep -q "projects/" "$OUT"
grep -q "hello-from-shell" "$OUT"
grep -q "spawned pid" "$OUT"
grep -q "PID  MODE" "$OUT"
grep -q "APP    ENTRY" "$OUT"
grep -q "hello from ELF-backed user app" "$OUT"
grep -q "syscall: int80=yes" "$OUT"
grep -q "scheduler: preemptive_tick=yes" "$OUT"
grep -q "sync ok" "$OUT"
grep -q "block: sectors=" "$OUT"
grep -q "gdt: kernel_cs=0x08" "$OUT"
grep -q "heap used=" "$OUT"
grep -q "ticks=" "$OUT"

cat "$OUT"
printf '\nsmoke: ok\n'
