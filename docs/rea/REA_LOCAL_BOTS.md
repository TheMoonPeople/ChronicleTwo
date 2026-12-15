# REA Local for Grok Bots (Xenomecca)
Goal: push cheap, bulk reverse-engineering work onto Xenomecca's local tools so bots spend fewer tokens.
Run these through your Shell machine connection to Xenomecca (machineId f0fedbd9-0ee0-4aac-bf44-ff0d5d383cd0).

## 1. Zero tokens, no GPU, no lease needed: REA CLI
    C:\Users\rickf\REA-Local-Work\bin\rea.cmd <command> <binary> [args] --format md --token-limit 2000
Useful commands: analyze, inspect, search <bin> <pattern>, decompile <bin> --procedure <name|0xaddr>,
decompile-all <bin> (writes every function to a folder), function, xrefs, read-bytes, search-bytes,
inspect-pe-imports, inspect-native-exports, inspect-byte-entropy, address-to-file-offset, compare.
Full list: rea.cmd --help ; per command: rea.cmd <command> --help ; JSON for scripts: --format json.
Ghidra-backed commands take ~30-60 s on first run per binary (CPU/Java only). Calls are logged to logs\rea-cli.log.
Write output into projects\<name>\out\ ; never write next to originals on K: or under C:\REA*.

## 2. Local model (costs GPU time, not Grok tokens): rea-ask
    C:\Users\rickf\REA-Local-Work\bin\rea-ask.cmd --project dark-cloud-2 --prompt "Summarize what FUN_00123 does" --out C:\Users\rickf\REA-Local-Work\projects\dark-cloud-2\out\fun123.md
Options: --prompt-file f | --out f (default projects\<p>\out\rea-ask-<time>.md) | --keep (leave model loaded)
         --force (ignore a foreign GPU lease - only with Rick's OK) | --timeout-min 20 | --check-lease | --list
- Checks the Kinesis lease (Modiasys :8112). If another lane holds the Xenomecca GPU it prints REFUSED and exits 3.
- Otherwise takes a gpu lease as "rea-local-ask", runs `opencode run` in the project with the rea MCP tools
  (agent rea-ask: no edits, no shell, no web), prints the answer and saves it, then unloads the model
  (ollama stop) and releases the lease. Logged to logs\rea-ask.log.
- Exit codes: 0 ok, 2 bad args, 3 refused (lease), 124 timeout.
- gpt-oss:20b with 32K context: give it narrow, single questions. Its answers are a first draft, not proof.

## When to use what
Local (rea.cmd first, rea-ask second):
- bulk decompile (decompile-all), string / function / byte-pattern scans, import/export listings
- first-pass triage: "which of these 200 functions touch the save buffer?", labelling candidates, summaries
- anything repetitive where you would otherwise paste large pseudocode into your own context
Keep with the Grok Bot:
- judgment calls: what a finding means, what to patch, priorities, anything shipped to Rick
- verifying rea-ask claims against the evidence (addresses, offsets) before relying on them
- anything touching originals, builds or other machines

## Projects
projects\<name>\AGENTS.md says what each project is. New one: C:\Users\rickf\REA-Local-Work\New-REA-Project.cmd <name>
Rules: K:, C:\REA* and project source folders are read-only; never delete anything on K:.
