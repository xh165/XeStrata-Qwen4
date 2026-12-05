# Qwen4-35B-A3B Q4_K_M on Intel Arc Pro B70

Status: development snapshot; model inference on B70 is **not yet verified**.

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

The isolated `q4_lite` free-mode engine built successfully with the pinned
toolchain. `--version` and `--help` ran. CTest ran 26 tests: 18 passed, 5 were
skipped, and 3 failed (CTest reported 88% passed with skipped tests excluded).
The passing tests include
tokenizer-adjacent infrastructure, GDN chunk, W8A8 GEMM, PLE reader, and several
image parity checks. These are component tests, not Qwen4 end-to-end inference.

Failures:

1. `moss_dit_parity`: three W8A8 comparisons exceeded their tolerances. Reported
   relative errors were 1.68e-2 (tolerance 1e-2), 6.86e-3 (5e-3), and 1.01e-2
   (5e-3). The FP16 checks in the same test passed.
2. `mf_train_parity`: one `lora_zero_rows` training GEMM on the engine's own
   kernel path failed to run. Level Zero returned
   `UR_RESULT_ERROR_DEVICE_LOST` (error 20). Before device loss, the reference
   comparison also reported 15 values over tolerance.
3. `image_lora_selftest`: failed in the same CTest run; the log records a fatal
   Level Zero device-lost event during GPU work.

Around the device-lost event, the kernel log recorded Xe GT PPGTT page faults
with `-ENOENT`, an engine memory CAT error, a CCS engine reset, and a timed-out
job. A GPU hang marker and device coredump were reported. This establishes that
the GPU runtime became unhealthy during the test run; it does not establish the
root cause or prove a hardware defect.

The run used `ctest -j 8`, while the image/training tests submit work to the same
physical GPU. The tests had no shared-device resource lock. That makes
concurrent GPU resource/queue contention a credible contributor, but the log
does not prove it was the sole cause. A CTest resource lock has now been added
for the image/training GPU tests so `ctest -j` will not overlap them. The
observed numeric mismatches remain unconfirmed until those tests are rerun
serially on a recovered device; tolerances were not relaxed.

The patched CMake project was reconfigured on the isolated build tree, and its
CTest JSON manifest lists the image/training GPU tests under the same
`strata_gpu` resource lock. This verifies test scheduling metadata only; no GPU
test was rerun after the device-lost event.

No GPU reset or host reboot was performed as part of the follow-up. Further GPU
tests were stopped to preserve the state and avoid compounding the failure.

## Not verified

- Qwen4 model load, prompt prefill, token generation, or output correctness on
  B70.
- 4K/16K/64K/128K/256K context operation or any performance number.
- MTP loading, acceptance rate, or speedup. Source inspection indicates that
  the current engine's existing MTP eligibility path is not yet confirmed for
  `qwen4exp`.
- Full 1M context, vision, long-context retrieval, or training.
- The untested hardware and build configurations listed in the project plan.

## Safe continuation

Before another GPU test, recover the B70 runtime through the operator's normal
device recovery procedure and confirm the device is healthy. Then first rerun
only the smallest relevant isolated self-test; do not load the full Qwen4 model
until device stability is established. Investigate the failing W8A8 parity and
training-kernel path separately. Keep inference, MTP, and training claims marked
unverified until directly exercised.
