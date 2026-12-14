/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#pragma once

struct mCore;

void mWasmInitPeripherals(struct mCore* core);
void mWasmPublishRumble(void);
void mWasmStopRumble(void);
void mWasmResetRumble(void);
