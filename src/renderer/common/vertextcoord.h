// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/vertextcoord.h). See docs/licensing.md.
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Genuine name and accessor set from the released Jupiter tools/shared/engine/vertextcoord.h (its non-Glide branch;
// the LGLIDE_COMPILE variants, which scale by rhw, are omitted: no LT1 Glide build is reconstructed). Evidence for LT1:
// the Shogo Mac renderer (retail 1.0) calls TLVertex::SetTCoordsRaw(float, float) from r_DrawSpriteObjectParams and
// emits SetTCoords/SetTCoordsRaw (each two float stores), TU and TV. Included inside the vertex class body.
// This module defines the vertex TCoord accessors.

	void Setup(float inRHW, float inTU, float inTV)
	{
		rhw = inRHW;
		tu = inTU;
		tv = inTV;
	}
	void SetTCoords(float inTU, float inTV)
	{
		tu = inTU;
		tv = inTV;
	}
	void SetTCoordsRaw(float inTU, float inTV)
	{
		tu = inTU;
		tv = inTV;
	}
	void TranslateTCoords() {}

	float TU() {return tu;}
	float TV() {return tv;}
