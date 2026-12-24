#pragma once

/// @defgroup access Field access
/// Field access types, named as in the ST reference manuals. The write function
/// tells Groov which value leaves a bit unchanged (its identity), so a write to
/// one field skips the read-modify-write and never touches the others.
#include <groov/groov.hpp>

namespace erworks::stm32::common::access {
/// @addtogroup access
/// @{

/// Read-write: a partial write reads the register back (read-modify-write).
using rw = groov::w::replace;
/// Read-only.
using ro = groov::read_only<groov::w::ignore>;
/// Write-only; a partial write needs identities for the other fields.
using wo = groov::write_only<groov::w::replace>;

/// Read, set by writing 1; writing 0 has no effect.
using rs    = groov::w::one_to_set;
/// Read, clear by writing 1; writing 0 has no effect (status flags).
using rc_w1 = groov::w::one_to_clear;
/// Read, clear by writing 0; writing 1 has no effect (status flags).
using rc_w0 = groov::w::zero_to_clear;

/// Write-only, writing 1 sets something elsewhere; 0 has no effect (GPIO BSRR
/// BS).
using w1s = groov::write_only<groov::w::one_to_set>;
/// Write-only, writing 1 clears something elsewhere; 0 has no effect (GPIO BSRR
/// BR, DMA IFCR, interrupt clear registers).
using w1c = groov::write_only<groov::w::one_to_clear>;

/// Toggle by writing 1; writing 0 has no effect (USB EPR DTOG and STAT, "t" and
/// "rt_w1" in the manuals). Groov has no set or clear for it: write the bits.
struct toggle_w1 {
  using id_spec = groov::m::zero;
};

using t = toggle_w1;

/// Read, cleared by reading; writing has no effect (counters and flags, SVD
/// readAction "clear"). Its identity is any value, so it never forces a read
/// back itself.
/// shortcut: Groov still reads the whole register when another field of a
/// partial write needs a read-modify-write, and that read clears rc_r fields;
/// write such registers in full (groov::write with every writable field) if the
/// flags matter.
using rc_r = groov::read_only<groov::w::ignore>;

/// @}
} // namespace erworks::stm32::common::access
