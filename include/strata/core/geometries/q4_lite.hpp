// SPDX-FileCopyrightText: 2026 MistVVK and the XeStrata contributors
// SPDX-License-Identifier: LGPL-3.0-or-later
// include/strata/core/geometries/q4_lite.hpp - Qwen4-35B-A3B (qwen4exp) geometry.
#pragma once

namespace strata::core {

inline constexpr const char* kGeometryName = "q4_lite";
inline constexpr ModelGeometry kCompiledGeometry{
    .n_embd = 2048,
    .n_layers = 40,
    .qsa_interval = 4,
    .ssm_state_size = 128,
    .ssm_k_heads = 16,
    .ssm_v_heads = 32,
    .ssm_d_conv = 4,
    .ssm_conv_channels = 8192,
    .ssm_value_dim = 4096,
    .n_head = 16,
    .n_head_kv = 2,
    .head_dim = 256,
    .idx_q_heads = 4,
    .idx_key_dim = 128,
    .hc = 4,
    .hc_lr = 256,
    .n_expert = 256,
    .n_ff = 512,
};

}  // namespace strata::core
