/* xy gives points A0 and A1 in both sides of hypotenusa.
   Point A2 at the rectangle has the same x (y) coordinate than A0 if whichside is 0 (1) */
static void draw_straight_triangle
(uint32_t *canvas, int ystride, const float *xy, uint32_t color, int whichside, const int *xyminmax) {
	int dx = xy[2] - xy[0],
		dy = xy[3] - xy[1];

	int steep = Abs(xy[3] - xy[1]) >= Abs(xy[2] - xy[0]);
	float n_per_m = !steep ? (float)dy / dx : (float)dx / dy;

	float m0 = xy[0*2 + steep],
		  m1 = xy[1*2 + steep],
		  na = xy[0*2 + !steep],
		  /* if whichside == ndim (= !steep), nb (constant) is the same as n in the start,
			 otherwise it is the same as n in the end */
		  nb = xy[(whichside != !steep)*2 + !steep];

	if (m1 < m0) {
		m0 = m1;
		m1 = xy[0*2 + steep];
		na -= (m1-m0) * n_per_m;
	}

	int im0 = iceil(m0),
		im1 = iceil(m1);
	float mdiff0 = im0 - m0;

#define apu ((255<<16)-1)
	na += mdiff0 * n_per_m;
	int na_is_smaller = na < nb || (na == nb && n_per_m < 0);
	int ina, inb, ndiff;
	char invert_ndiff = 0;
	if (na_is_smaller) {
		ina = iceil(na);
		inb = iceil(nb);
		/* n is changed when ndiff == 1; with ina = 5 and na = 4.8, alpha = 0.2, but ndiff is 0.8 */
		ndiff = (na - ina + 1) * apu;
		invert_ndiff = 1;
	}
	else {
		ina = na;
		inb = nb;
		/* with ina = 5 and na = 5.8, alpha = 0.8 and ndiff = 0.8 */
		ndiff = (na - ina) * apu;
	}

	int i_n_per_m = n_per_m * apu;
	int add = n_per_m < 0 ? -1 : 1;

	if (n_per_m < 0) {
		i_n_per_m = -i_n_per_m; // always positive, ndiff goes from < 1 to 1
		/* with ina = 5 and na = 5.8, alpha is still 0.8 but ndiff = 0.2,
		   with ina = 5 and na = 4.8, alpha is still 0.2 but ndiff = 0.2 */
		ndiff = apu - ndiff;
		invert_ndiff = !invert_ndiff;
	}

#define alfa (invert_ndiff ? (apu-ndiff) >> 16 : ndiff>>16)
	uint32_t (*canvas2d)[ystride] = (void*)canvas;
	if (!steep) {
		for (; im0<im1; im0++) {
			tocanvas(&canvas2d[ina-na_is_smaller][im0], alfa, color);
			for (int nn=min(ina, inb); nn<max(ina, inb); nn++) canvas2d[nn][im0] = color;
			if ((ndiff += i_n_per_m) >= apu) ndiff -= apu, ina += add;
		}
	}
	else {
		for (; im0<im1; im0++) {
			tocanvas(&canvas2d[im0][ina-na_is_smaller], alfa, color);
			for (int nn=min(ina, inb); nn<max(ina, inb); nn++) canvas2d[im0][nn] = color;
			if ((ndiff += i_n_per_m) >= apu) ndiff -= apu, ina += add;
		}
	}
}

#undef apu
#undef alfa

void kahto_fill_triangle
(uint32_t *canvas, int ystride, const float *xycorners_, uint32_t color, const int *minmaxxy) {
	const float (*xycorners)[2] = (const void*)xycorners_;
	float e01[] = {xycorners[1][0] - xycorners[0][0], xycorners[1][1] - xycorners[0][1]};
	float e02[] = {xycorners[2][0] - xycorners[0][0], xycorners[2][1] - xycorners[0][1]};
	float crossproduct = e01[0] * e02[1] - e01[1] * e02[0];
	char swapped12 = crossproduct < 0;
	unsigned char order[] = {0, 1+swapped12, 1+!swapped12, 0}; // counterclockwise order

	float edges[3][3]; // Ax + By + C = 0; this form prevents infinite coefficients
	float minx = minmaxxy[2],
		  maxx = minmaxxy[0],
		  miny = minmaxxy[3],
		  maxy = minmaxxy[1];
	for (int i=0; i<3; i++) {
		const float *xy0 = xycorners[order[i+0]];
		const float *xy1 = xycorners[order[i+1]];
		float A = xy0[1] - xy1[1];
		float B = xy1[0] - xy0[0];
		float len = sqrt(A*A + B*B);
		edges[i][0] = A /= len;
		edges[i][1] = B /= len; // normalize: sqrt(A² + B²) == 1;
		edges[i][2] = -A*xy0[0] - B*xy0[1];

		/* using the same i in 0..3 loop here, though unrelated to things above */
		if (xycorners[i][0] < minx)
			minx = xycorners[i][0];
		if (xycorners[i][0] > maxx)
			maxx = xycorners[i][0];
		if (xycorners[i][1] < miny)
			miny = xycorners[i][1];
		if (xycorners[i][1] > maxy)
			maxy = xycorners[i][1];
	}

	int iminx = max(minmaxxy[0], minx);
	int iminy = max(minmaxxy[1], miny);
	int imaxx = min(minmaxxy[2], maxx)+1;
	int imaxy = min(minmaxxy[3], maxy)+1;

	for (int iy=iminy; iy<imaxy; iy++) {
		uint32_t *canv = canvas + iy * ystride;
		for (int ix=iminx; ix<imaxx; ix++) {
			float alpha = 1;
			for (int iedge=0; iedge<3; iedge++) {
				float *c = edges[iedge];
				float signeddist = c[0]*ix + c[1]*iy + c[2]; // divisor (sqrt(A² + B²)) was normalized to 1
				float alphanow = signeddist + 1; // -1 dist -> 0; 0 dist -> 1
				if (alphanow <= 0) // outside
					goto nextx;
				alpha = min(alpha, alphanow);
			}
			tocanvas(canv+ix, iroundpos(alpha*255), color);
nextx:
		}
	}
}
