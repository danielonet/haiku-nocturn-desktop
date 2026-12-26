/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the layout of the unlock dialog without a window: "make test" on Haiku.

#include "NocturneTest.h"
#include "UnlockLayout.h"


static UnlockMetrics
DesignMetrics(float scale)
{
	UnlockMetrics metrics;
	metrics.scale = scale;
	metrics.tabTextWidth = 148 * scale;
	metrics.keymapWidth = 111 * scale;
	metrics.buttonTextWidth = 57 * scale;
	return metrics;
}


static void
CheckFits(const UnlockLayout& layout)
{
	NOCTURNE_CHECK(layout.window.Contains(layout.panel));
	NOCTURNE_CHECK(layout.window.Contains(layout.tab));
	NOCTURNE_CHECK(layout.tab.bottom > layout.panel.top);
	NOCTURNE_CHECK(layout.tab.right <= layout.panel.right);
	NOCTURNE_CHECK(layout.panel.Contains(layout.field));
	NOCTURNE_CHECK(layout.panel.Contains(layout.eye));
	NOCTURNE_CHECK(layout.panel.Contains(layout.keymap));
	NOCTURNE_CHECK(layout.panel.Contains(layout.unlock));
	NOCTURNE_CHECK(layout.label.y < layout.field.top);
	NOCTURNE_CHECK(layout.title.y < layout.label.y);
	NOCTURNE_CHECK(layout.field.IsValid());
	NOCTURNE_CHECK(layout.field.right < layout.eye.left);
	NOCTURNE_CHECK(!layout.capsLock.Intersects(layout.keymap));
	NOCTURNE_CHECK(!layout.capsLock.Intersects(layout.field));
	NOCTURNE_CHECK(!layout.capsLock.Intersects(layout.unlock));
	NOCTURNE_CHECK(layout.keymapText.x < layout.keymap.right);
	NOCTURNE_CHECK(layout.ownerWidth > 0);
	NOCTURNE_CHECK(layout.ownerText.x + layout.ownerWidth < layout.unlock.left);
	NOCTURNE_CHECK(layout.poem[0].y > layout.panel.bottom);
	NOCTURNE_CHECK(layout.poem[kUnlockPoemLines - 1].y < layout.window.bottom);
}


int
main()
{
	NOCTURNE_CHECK(UnlockScale(12, 1440, 900) == 1);
	NOCTURNE_CHECK(UnlockScale(18, 2560, 1440) == 1.5f);
	NOCTURNE_CHECK(UnlockScale(12, 640, 480) * kUnlockWidth <= 640);
	NOCTURNE_CHECK(UnlockScale(40, 1920, 1080) * kUnlockHeight <= 1080);

	const float kScales[] = {0.85f, 1, 1.25f, 1.5f, 2};
	for (size_t i = 0; i < sizeof(kScales) / sizeof(kScales[0]); i++)
		CheckFits(LayOutUnlockDialog(DesignMetrics(kScales[i])));

	UnlockLayout design = LayOutUnlockDialog(DesignMetrics(1));
	NOCTURNE_CHECK(design.window == BRect(0, 0, 559, 299));
	NOCTURNE_CHECK(design.field == BRect(48, 112, 455, 149));
	NOCTURNE_CHECK(design.unlock == BRect(389, 192, 505, 229));
	NOCTURNE_CHECK(design.eye.right == design.unlock.right);
	NOCTURNE_CHECK(design.keymap.right == design.unlock.right);

	// long translations and names push things, but nothing overlaps
	UnlockMetrics wide = DesignMetrics(1);
	wide.tabTextWidth = 900;
	wide.keymapWidth = 900;
	wide.buttonTextWidth = 150;
	UnlockLayout pushed = LayOutUnlockDialog(wide);
	CheckFits(pushed);
	NOCTURNE_CHECK(pushed.field.Width() >= 400);
	NOCTURNE_CHECK(pushed.unlock.Width() >= wide.buttonTextWidth);

	return NocturneTestResult();
}
