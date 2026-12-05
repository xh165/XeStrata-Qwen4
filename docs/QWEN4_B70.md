# Qwen4-35B-A3B Q4_K_M on Intel Arc Pro B70

Status: Qwen4 model inference on B70 is **not yet verified**. The B70 component
and image-training validation failures described below have since been fixed
or routed around and rerun successfully; this does not establish Qwen4 inference
support.

This note records the local Qwen4 enablement work and the boundary reached on one
Intel Arc Pro B70 system. It deliberately does not present community results as
local results. Paths, host names, network addresses, and account details are
omitted.

## Source and build snapshot

- Base: XeStrata `xe0.2.23-1` (`e6dc3f07f`)
- Development branch: `qwen4-b70-development`
- Geometry and Qwen4 implementation: `46f12502d`
- Tokenizer `ignore_merges` fix: `dc6c61fe1`
- CMake 4.2 / oneDNN Ninja build fix: `944ab610d`
- License/build mode: `free`, SYCL/Level Zero backend
- Geometry: `q4_lite`
- Compiler: pinned Intel LLVM/DPC++ 7.2.1 (Clang 23.1.1)
- Build was isolated from the system XeStrata installation and existing service.

The CMake fix passes `CMAKE_BUILD_WITH_INSTALL_RPATH=ON` to the oneDNN
sub-build. With the tested CMake 4.2 + Ninja combination, this avoids a child
build failure during oneDNN's install-RPATH relink. This does not change the
engine's own build/install RPATH policy.

## Hardware and runtime tested

One Intel Arc Pro B70 (`8086:e223`, 32 GiB class) was used. The host had an
Intel Core i7-14700, Ubuntu with kernel `7.3.6-070306-generic`, Xe driver
`17012946`, and Level Zero runtime `1.15.39122`. These are the observed test
conditions, not a minimum requirement. Other B70 systems, operating systems,
drivers, runtimes, and build modes are **unverified**.

## Qwen4 model and tokenizer preparation

The tested main model was `Qwen4-35B-A3B-Q4_K_M.gguf`; its separate MTP file was
also inspected but not exercised by inference. The main GGUF was approximately
36.0 GB and described a `qwen4exp` model with 40 trunk layers, hidden size 2048,
16 attention heads / 2 KV heads, 256 experts with 8 selected, and 512 FFN width.
The model metadata describes a 1M native context. The separate MTP GGUF was
approximately 1.29 GB and described one next-token prediction layer.

Tokenizer handling was updated to recognize `pre=qwen4` and
`ignore_merges=true`. The tokenizer tests passed (19 tests; 5 model-dependent
tests skipped), and three actual-model encode/decode round trips matched.

The Q4 packer completed on the original model. The two PLE tensors that the
engine expects in BF16 required the explicit `--compat-bf16` conversion:

- 761 tensors indexed; 222 served natively;
- 83 tensors converted to engine form (80 exact, 3 rounded; maximum absolute
  rounding error reported as 0.00195);
- 3 PLE tensors converted to BF16, about 0.04 GiB;
- expert and PLE table bytes otherwise left unchanged.

This is packer evidence only; it does not establish that the packed model loads
or generates correctly on the GPU. The original GGUF was not overwritten.

## Build and test results

The isolated `q4_lite` free-mode engine builds with the pinned toolchain.
`--version` and `--help` ran. The following checks were completed on the B70
after fixing the validation failures; these are component and training-path
checks, not Qwen4 end-to-end inference:

- `moss_dit_parity`: passed with the default Level Zero path selecting Q8_0.
  W8A8 remains an explicit opt-in (`STRATA_MOSS_W8A8=1`) and still exceeds the
  tested parity tolerances on this B70. The default change does not claim to fix
  W8A8 numerics.
- Full Mage-Flow reference parity: `mf_train_ref` reported `0 over tolerance`,
  including DoRA, real-shape DoRA, LoKr, real-shape LoKr, LoKr attention, and
  causal attention.
- `ctest -R image_lora_selftest --output-on-failure`: 1/1 passed.
- The relevant targets (`moss_dit_parity`, `strata-image-mf-train-probe`, and
  `strata-image-lora-probe`) built successfully in the isolated build tree.
- `python3 tools/settings_register.py --check` and `git diff --check` passed.

The fixes add a serial fallback for irregular/narrow XMX GEMM shapes whose
subgroup path left output elements unwritten, a bounded scalar LoRA input
gradient fallback for small DoRA shapes, and a Level Zero causal-attention path
that avoids a reproducible crash in the oneDNN Graph / IGC `sdpa_bwd` JIT route.
The latter is a workaround; it is not an IGC fix. GPU validation tests are
serialized with a CTest resource lock to avoid concurrent use of the shared
device.

These results establish that the listed component tests passed under the
recorded setup. They do not establish that the earlier device-lost event had a
single root cause or that all GPU workloads are stable.

## Not verified

- Qwen4 model load, prompt prefill, token generation, or output correctness on
  B70.
- 4K/16K/64K/128K/256K context operation or any performance number.
- MTP loading, acceptance rate, or speedup. Source inspection indicates that
  the current engine's existing MTP eligibility path is not yet confirmed for
  `qwen4exp`.
- Full 1M context, vision, long-context retrieval, or training.
- The untested hardware and build configurations listed in the project plan,
  including `contrib-llvm`, CUDA/NVIDIA, ROCm/AMD, Windows, and other B70
  systems.

## Safe continuation

The next Qwen4 milestone is an isolated model-load and short inference check on
a healthy B70, followed by context and MTP validation. Keep those capabilities
and all performance claims marked unverified until directly exercised. If
testing W8A8, treat it as a separate numerical-validation task; the default
Level Zero configuration uses Q8_0 for MOSS image operations.
