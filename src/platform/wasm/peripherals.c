/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "peripherals.h"

#include <emscripten.h>
#include <mgba/core/core.h>
#include <mgba/gba/interface.h>
#include <mgba/internal/gba/gba.h>
#include <stdatomic.h>

// The browser writes sensor samples. The emulation thread reads them on demand.
static atomic_int tiltX;
static atomic_int tiltY;
static atomic_int gyroZ;
static atomic_int light;
static struct mRumbleIntegrator rumble;
static atomic_int peak;
static bool vibrating;

EMSCRIPTEN_KEEPALIVE void setSolarLevel(int level) {
	int value = 0x16;
	if (level > 0) {
		value += GBA_LUX_LEVELS[level > 10 ? 9 : level - 1];
	}
	atomic_store(&light, 0xFF - value);
}

EMSCRIPTEN_KEEPALIVE void setMotion(float x, float y, float z) {
	// Match the tilt range of an SDL stick and leave headroom for signed gyro samples.
	atomic_store(&tiltX, x * 0x1C000000);
	atomic_store(&tiltY, y * 0x1C000000);
	atomic_store(&gyroZ, z * 0x40000000);
}

static uint8_t readLight(struct GBALuminanceSource* source) {
	UNUSED(source);
	return atomic_load(&light);
}

static int32_t readX(struct mRotationSource* source) {
	UNUSED(source);
	return atomic_load(&tiltX);
}

static int32_t readY(struct mRotationSource* source) {
	UNUSED(source);
	return atomic_load(&tiltY);
}

static int32_t readZ(struct mRotationSource* source) {
	UNUSED(source);
	return atomic_load(&gyroZ);
}

static void setRumble(struct mRumbleIntegrator* source, float level) {
	UNUSED(source);
	// Keep short pulses when several emulated frames share a browser frame.
	int value = (int) (level * 65535);
	if (value > atomic_load(&peak)) {
		atomic_store(&peak, value);
	}
}

void mWasmInitPeripherals(struct mCore* core) {
	static struct GBALuminanceSource solar = { .readLuminance = readLight };
	static struct mRotationSource rotation = {
		.readTiltX = readX,
		.readTiltY = readY,
		.readGyroZ = readZ,
	};
	setSolarLevel(0);
	setMotion(0, 0, 0);
	mRumbleIntegratorInit(&rumble);
	rumble.setRumble = setRumble;
	int devices = 0;
	if (core->platform(core) == mPLATFORM_GBA) {
		struct GBA* gba = core->board;
		devices = gba->memory.hw.devices;
		core->setPeripheral(core, mPERIPH_ROTATION, &rotation);
		core->setPeripheral(core, mPERIPH_GBA_LUMINANCE, &solar);
		core->setPeripheral(core, mPERIPH_RUMBLE, &rumble.d);
	}
	EM_ASM({
		Module['gbaPeripherals'] = ({ solar: !!$0, gyro: !!$1, tilt: !!$2, rumble: !!$3 });
	}, devices & HW_LIGHT_SENSOR, devices & HW_GYRO, devices & HW_TILT, devices & HW_RUMBLE);
}

void mWasmPublishRumble(void) {
	int value = atomic_exchange(&peak, 0);
	if (value || vibrating) {
		vibrating = value != 0;
		EM_ASM({ if (Module['onRumble']) Module['onRumble']($0); }, value / 65535.0);
	}
}

void mWasmStopRumble(void) {
	atomic_store(&peak, 0);
	mWasmPublishRumble();
}

// The cartridge state does not include the external motor's last command.
void mWasmResetRumble(void) {
	mRumbleIntegratorReset(&rumble);
	mWasmStopRumble();
}
