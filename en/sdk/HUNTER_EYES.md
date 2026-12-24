# Optional read-only hunter eye shape snapshot V1

> English translation of [sdk/猎人眼型.md](../../sdk/猎人眼型.md). The Chinese original is the reference. For plugin developers.

[EffectiveFaceV1.h](../../sdk/EffectiveFaceV1.h) is the query-side contract the shape key system already implements, for Steam 421810, Windows x64. It is separate from WSK1, MHWKEYS and personal profiles. WorldMakeover.dll doesn't need installing for now and doesn't need changing. The query side was checked against a local simulated provider, not yet with a released appearance manager that has this export.

## Provider contract

The optional export is `WorldMakeoverQueryEffectiveFaceV1`; the signature is in the header, 8-byte aligned. The caller provides a 56-byte request and a 160-byte output buffer. Both sides check lengths, ABI version 1 and reserved fields. On success, copy target field by field and write the source and values really chosen this time. Don't keep pointers across calls, call back into the query side, or wait on the animation thread.

- Match the current object with owner, unit, model, skeleton, pose and count together. All ids are for equality only. instance changes when the character or resource is rebuilt, an address is reused or the provider restarts.
- For native, source must be owner. For donor, source must be the real source and not the same as owner. A change of source, face swap switch, effective values or resource, including A → B → A, updates revision. Normal pose rotation only updates publication. None of the three version ids or the source may be zero.
- tracks, scaleTable and restTable match +8, +0x10 and +0x30 of the real edit object. The receiver only reads resources it has checked itself. sex and edit10c, edit112, edit118 are value copies from this input; don't keep the temporary edit object.
- Publish only immutable records finished in the same round with confirmed ownership. finalY is the final local Y of bones 321, 325, 334, 338 in that order. While updating or with unclear pairing return UPDATING / UNCERTAIN; missing items MISSING; incompatible version INCOMPATIBLE. Never stitch neighbouring frames together.

## What the shape key side does

Two reads of the same pose must match publication, values and the final values of all four eyelids. A change of character instance, source, version, base table or input resets that character's calibration and cache. Normal double buffering and new frames don't clear the neutral base. Abnormal snapshots are never treated as local face-sculpt data.

Only when the query returns UPDATING and character, face model, skeleton, module and base resources still match may sampling fallback and draw submit reuse the expression confirmed in the last 64 ms. Native sources must also match eye shape values. Reuse accepts no new samples and doesn't extend the limit. UNCERTAIN, missing items, invalid replies and confirmed face swaps get no grace period. wmpBusyReuses in the log counts reuses; one frame may be rechecked several times.

Without an appearance manager the native face is checked directly. The checked appearance manager 1.1.0 build doesn't replace the local donor and can't replace the preview face in save select without a local donor. Only when the build marker, current identity, controller and face slot all match are these two native paths allowed. Other characters on old versions, unknown builds or unsupported resources keep the old measurement. NPCs and Palicoes don't use this API.
