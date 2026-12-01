# 7-Day C-to-Silicon Lockdown Starter Pack Location

The unified, self-contained 7-day systems engineering starter pack lives in the sibling directory:

👉 **[`../c_to_silicon/`](../c_to_silicon/README.md)** (`/home/uni-kernel/dev/Prog-Lang/C-lab/personal_work/c_to_silicon`)

```bash
cd /home/uni-kernel/dev/Prog-Lang/C-lab/personal_work/c_to_silicon
make probe && make compdb && make test
```

## Mapping of Files in `module_01_week/` to `c_to_silicon/`

| Existing File in `module_01_week/` | Integrated Into `c_to_silicon/` |
| :--- | :--- |
| `phase_i_deep_dive_notes_toolchain_translation_and_the_c_abstract_machine.md` | **Day 01** (`labs/day01_translation_elf_startup/` + `docs/04_TOOLCHAIN_FORENSICS.md`) |
| `day1_integer_types/types.c` | **Day 02** (`labs/day02_data_model_twos_comp/`) |
| `gpt_module01_topics_expl.md` (Parts 1–13) | **Days 02–05** (`docs/05_C99_STANDARD_TRAPS_GATE.md` + `labs/day02`..`day05`) |
| `week_plan.md` (Day 7 Telemetry Header Engine) | **Day 06** (`labs/day06_telemetry_capstone/`) |
| `Module_01_Progress_and_RIFT_Capstone.md` (Milestones 0–2 & Completion Gate) | **Day 07** (`labs/day07_rift_foundation/` + `PROGRESS.md`) |
