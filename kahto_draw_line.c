static void kahto_draw_line
(uint32_t *canvas1d, int ystride, const float *yxyx, const int *area,
 const struct kahto_linestyle *style, struct kahto_figure *fig) {
	float radius = tofpixels(style->thickness, fig) * 0.5;

	const float (*yx)[2] = (const void*)yxyx;
	float params[3]; // line: p0*y + p1*x + p2 = 0
	params[1] = yx[0][0] - yx[1][0];
	params[0] = yx[1][1] - yx[0][1];
	float d = sqrt(params[0]*params[0] + params[1]*params[1]);
	params[0] /= d;
	params[1] /= d;
	params[2] = -(params[0]*yx[0][0] + params[1]*yx[0][1]);

	int minx = yx[1][1] < yx[0][1],
		miny = yx[1][0] < yx[0][0];
	int x0 = ifloor(yx[minx][1] - radius),
		x1 = iceil(yx[!minx][1] + radius) + 1,
		y0 = ifloor(yx[miny][0] - radius),
		y1 = iceil(yx[!miny][0] + radius) + 1;
	update_max(x0, area[0]);
	update_min(x1, area[2]);
	update_max(y0, area[1]);
	update_min(y1, area[3]);
	if (x0 >= x1 || y0 >= y1)
		return;

	/* Normal lines that show the ends of the drawn line. */
	float normals[2][3];
	for (int iend=0; iend<2; iend++) {
		normals[iend][0] = params[1];
		normals[iend][1] = -params[0];
		normals[iend][2] = -(normals[iend][0]*yx[iend][0] + normals[iend][1]*yx[iend][1]);
		if (normals[iend][0]*yx[!iend][0] + normals[iend][1]*yx[!iend][1] + normals[iend][2] < 0)
			for (int ip=0; ip<3; ip++)
				normals[iend][ip] *= -1; // the other end, and thus the whole line goes to the positive side
	}

	uint32_t (*canvas)[ystride] = (void*)canvas1d;
	uint32_t color = style->color;
	int x = x0, y = y0, xleft, xright;
	float dmem[3], dmem1[3];
	float alpha = multiline_get_alpha(params, normals, radius, dmem, x, y);
	/* find a nonzero alpha */
	while (!alpha) {
		while (x+1 < x1) {
			++x;
			if ((alpha = multiline_get_alpha_nextx(params, normals, radius, dmem)))
				goto found_left;
		}
		if (++y >= y1)
			break;
		if ((alpha = multiline_get_alpha_nexty(params, normals, radius, dmem)))
			goto found_right;

		while (x > x0) {
			--x;
			if ((alpha = multiline_get_alpha_prevx(params, normals, radius, dmem)))
				goto found_right;
		}
		if (++y >= y1)
			break;
		alpha = multiline_get_alpha_nexty(params, normals, radius, dmem);
	}
	if (!alpha)
		return;

found_left:
	memcpy(dmem1, dmem, sizeof(dmem));
	tocanvasf(canvas[y]+x, alpha, color);

	xleft = xright = x;
	while (xright+1 < x1) {
		++xright;
		if (!(alpha = multiline_get_alpha_nextx(params, normals, radius, dmem1)))
			break;
		tocanvasf(canvas[y]+xright, alpha, color);
	}

	if (0) {
found_right:
		memcpy(dmem1, dmem, sizeof(dmem));
		tocanvasf(canvas[y]+x, alpha, color);
		xleft = xright = x;
		while (xleft > x0) {
			--xleft;
			if (!(alpha = multiline_get_alpha_prevx(params, normals, radius, dmem)))
				break;
			tocanvasf(canvas[y]+xleft, alpha, color);
		}
	}

	while (++y < y1) {
		alpha = multiline_get_alpha_nexty(params, normals, radius, dmem);
		int left_was_nonzero = alpha > 0;
		/* go midwards until alpha > 0 */
		while (!alpha && xleft+1 < xright) {
			++xleft;
			alpha = multiline_get_alpha_nextx(params, normals, radius, dmem);
		}
		tocanvasf(canvas[y]+xleft, alpha, color);
		int memxleft = xleft; // mark the start of area from left
		/* go midwards until alpha == 1 */
		if (alpha < 1)
			while (xleft+1 < xright) {
				++xleft;
				alpha = multiline_get_alpha_nextx(params, normals, radius, dmem);
				if (alpha >= 1)
					break;
				tocanvasf(canvas[y]+xleft, alpha, color);
			}
		int there_is_1_between_leftright = alpha >= 1;

		alpha = multiline_get_alpha_nexty(params, normals, radius, dmem1);
		int right_was_nonzero = alpha > 0;
		/* go midwards until alpha > 0 */
		while (!alpha && xright-1 > xleft) {
			--xright;
			alpha = multiline_get_alpha_prevx(params, normals, radius, dmem1);
		}
		if (xright > xleft) // might not be if width == 1
			tocanvasf(canvas[y]+xright, alpha, color);
		int memxright = xright; // mark the start of area from right
		/* go midwards until alpha == 1 */
		if (alpha < 1) {
			if (there_is_1_between_leftright)
				while (1) {
					--xright;
					alpha = multiline_get_alpha_prevx(params, normals, radius, dmem1);
					if (alpha >= 1)
						break;
					if (xright <= xleft)
						asm ("int $3");
					tocanvasf(canvas[y]+xright, alpha, color);
				}
			else
				while (xright-1 > xleft) {
					alpha = multiline_get_alpha_prevx(params, normals, radius, dmem1);
					tocanvasf(canvas[y]+xright, alpha, color);
					--xright;
				}
		}

		if (there_is_1_between_leftright)
			for (int x=xleft; x<=xright; x++)
				canvas[y][x] = color;

		if (left_was_nonzero && memxleft > x0) {
			alpha = multiline_get_alpha_jumpx(params, normals, radius, dmem, memxleft-1 - xleft);
			xleft = memxleft-1;
			while (alpha > 0) {
				tocanvasf(canvas[y]+xleft, alpha, color);
				if (xleft <= x0)
					break;
				--xleft;
				alpha = multiline_get_alpha_prevx(params, normals, radius, dmem);
			}
		}
		else {
			multiline_jumpx(params, normals, radius, dmem, memxleft - xleft);
			xleft = memxleft;
		}

		if (right_was_nonzero && memxright < x1-1) {
			alpha = multiline_get_alpha_jumpx(params, normals, radius, dmem1, memxright+1 - xright);
			xright = memxright+1;
			while (alpha > 0) {
				tocanvasf(canvas[y]+xright, alpha, color);
				if (xright >= x1-1)
					break;
				++xright;
				alpha = multiline_get_alpha_nextx(params, normals, radius, dmem1);
			}
		}
		else {
			multiline_jumpx(params, normals, radius, dmem1, memxright - xright);
			xright = memxright;
		}
	} // while y < y1
}
