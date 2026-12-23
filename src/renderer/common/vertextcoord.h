// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (tools/shared/engine/vertextcoord.h). See docs/licensing.md.
// Vertex texture coordinate accessors, included inside the vertex class.
// Original file name unknown.
// Shogo Mac names SetTCoords and SetTCoordsRaw. Reconstructed source, not original Monolith source.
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
