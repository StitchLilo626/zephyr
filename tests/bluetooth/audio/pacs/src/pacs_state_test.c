/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-FileCopyrightText: Copyright (c) 2026 WEI Qinggang
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/bluetooth/audio/audio.h>
#include <zephyr/bluetooth/audio/lc3.h>
#include <zephyr/bluetooth/audio/pacs.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/sys/util_macro.h>
#include <zephyr/ztest.h>

#define PACS_STATE_PARAM(_snk_pac, _snk_loc, _src_pac, _src_loc)                                   \
	(struct bt_pacs_register_param)                                                            \
	{                                                                                          \
		IF_ENABLED(CONFIG_BT_PAC_SNK, (.snk_pac = (_snk_pac),))                            \
		IF_ENABLED(CONFIG_BT_PAC_SNK_LOC, (.snk_loc = (_snk_loc),))                        \
		IF_ENABLED(CONFIG_BT_PAC_SRC, (.src_pac = (_src_pac),))                            \
		IF_ENABLED(CONFIG_BT_PAC_SRC_LOC, (.src_loc = (_src_loc),))                        \
	}

static const struct bt_audio_codec_cap test_codec_cap = BT_AUDIO_CODEC_CAP_LC3(
	BT_AUDIO_CODEC_CAP_FREQ_16KHZ, BT_AUDIO_CODEC_CAP_DURATION_10,
	BT_AUDIO_CODEC_CAP_CHAN_COUNT_SUPPORT(1), 40U, 40U, 1U, BT_AUDIO_CONTEXT_TYPE_MEDIA);

static struct bt_pacs_cap test_snk_cap = {
	.codec_cap = &test_codec_cap,
};

static struct bt_pacs_cap test_src_cap = {
	.codec_cap = &test_codec_cap,
};

static bool count_cap_cb(const struct bt_pacs_cap *cap, void *user_data)
{
	size_t *count = user_data;

	ARG_UNUSED(cap);
	(*count)++;

	return true;
}

static void pacs_state_after(void *fixture)
{
	int err;

	ARG_UNUSED(fixture);

	/* Clean up any capabilities if PACS is still registered */
	(void)bt_pacs_cap_unregister(BT_AUDIO_DIR_SINK, &test_snk_cap);
	(void)bt_pacs_cap_unregister(BT_AUDIO_DIR_SOURCE, &test_src_cap);

	err = bt_pacs_unregister();
	zassert_true(err == 0 || err == -EALREADY, "Unexpected return value %d", err);
}

ZTEST_SUITE(pacs_state_suite, NULL, NULL, NULL, pacs_state_after, NULL);

static void assert_unregistered_api_behavior(void)
{
	enum bt_audio_location location = BT_AUDIO_LOCATION_FRONT_CENTER;
	size_t cap_count = 0U;
	int err;

	err = bt_pacs_set_location(BT_AUDIO_DIR_SINK, BT_AUDIO_LOCATION_FRONT_LEFT);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SNK_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected set_location(SINK) err %d", err);

	err = bt_pacs_set_location(BT_AUDIO_DIR_SOURCE, BT_AUDIO_LOCATION_FRONT_RIGHT);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SRC_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected set_location(SOURCE) err %d", err);

	err = bt_pacs_get_location(BT_AUDIO_DIR_SINK, &location);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SNK_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected get_location(SINK) err %d", err);

	err = bt_pacs_get_location(BT_AUDIO_DIR_SOURCE, &location);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SRC_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected get_location(SOURCE) err %d", err);

	err = bt_pacs_set_supported_contexts(BT_AUDIO_DIR_SINK, BT_AUDIO_CONTEXT_TYPE_MEDIA);
	zassert_equal(err, -EINVAL, "Unexpected set_supported_contexts(SINK) err %d", err);

	err = bt_pacs_set_supported_contexts(BT_AUDIO_DIR_SOURCE, BT_AUDIO_CONTEXT_TYPE_MEDIA);
	zassert_equal(err, -EINVAL, "Unexpected set_supported_contexts(SOURCE) err %d", err);

	err = bt_pacs_set_available_contexts(BT_AUDIO_DIR_SINK, BT_AUDIO_CONTEXT_TYPE_UNSPECIFIED);
	zassert_equal(err, -EINVAL, "Unexpected set_available_contexts(SINK) err %d", err);

	err = bt_pacs_set_available_contexts(BT_AUDIO_DIR_SOURCE,
					     BT_AUDIO_CONTEXT_TYPE_UNSPECIFIED);
	zassert_equal(err, -EINVAL, "Unexpected set_available_contexts(SOURCE) err %d", err);

	zassert_equal(bt_pacs_get_available_contexts(BT_AUDIO_DIR_SINK),
		      BT_AUDIO_CONTEXT_TYPE_NONE);
	zassert_equal(bt_pacs_get_available_contexts(BT_AUDIO_DIR_SOURCE),
		      BT_AUDIO_CONTEXT_TYPE_NONE);

	err = bt_pacs_cap_register(BT_AUDIO_DIR_SINK, &test_snk_cap);
	zassert_equal(err, -EINVAL, "Unexpected cap_register(SINK) err %d", err);

	err = bt_pacs_cap_register(BT_AUDIO_DIR_SOURCE, &test_src_cap);
	zassert_equal(err, -EINVAL, "Unexpected cap_register(SOURCE) err %d", err);

	bt_pacs_cap_foreach(BT_AUDIO_DIR_SINK, count_cap_cb, &cap_count);
	bt_pacs_cap_foreach(BT_AUDIO_DIR_SOURCE, count_cap_cb, &cap_count);
	zassert_equal(cap_count, 0U, "Expected 0 caps while unregistered, got %zu", cap_count);
}

static ZTEST(pacs_state_suite, test_pacs_unregistered_matches_never_registered)
{
	const struct bt_pacs_register_param pacs_param = PACS_STATE_PARAM(true, true, true, true);
	int err;

	/* Before any registration */
	assert_unregistered_api_behavior();

	/* Register, then unregister, and verify identical behavior */
	err = bt_pacs_register(&pacs_param);
	zassert_equal(err, 0, "bt_pacs_register failed: %d", err);

	err = bt_pacs_unregister();
	zassert_equal(err, 0, "bt_pacs_unregister failed: %d", err);

	assert_unregistered_api_behavior();
}

static ZTEST(pacs_state_suite, test_pacs_set_location_without_loc_char)
{
	const struct bt_pacs_register_param pacs_param = PACS_STATE_PARAM(true, false, true, false);
	int err;

	err = bt_pacs_register(&pacs_param);
	zassert_equal(err, 0, "bt_pacs_register failed: %d", err);

	err = bt_pacs_set_location(BT_AUDIO_DIR_SINK, BT_AUDIO_LOCATION_FRONT_LEFT);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SNK_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected set_location(SINK) err %d", err);

	err = bt_pacs_set_location(BT_AUDIO_DIR_SOURCE, BT_AUDIO_LOCATION_FRONT_RIGHT);
	zassert_equal(err, IS_ENABLED(CONFIG_BT_PAC_SRC_LOC) ? -ENOENT : -EINVAL,
		      "Unexpected set_location(SOURCE) err %d", err);
}

static ZTEST(pacs_state_suite, test_pacs_values_preserved_across_reregister)
{
	const struct bt_pacs_register_param pacs_param = PACS_STATE_PARAM(true, true, true, true);
	enum bt_audio_location location = BT_AUDIO_LOCATION_MONO_AUDIO;
	size_t cap_count = 0U;
	int err;

	err = bt_pacs_register(&pacs_param);
	zassert_equal(err, 0, "bt_pacs_register failed: %d", err);

	if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
		err = bt_pacs_set_location(BT_AUDIO_DIR_SINK, BT_AUDIO_LOCATION_FRONT_RIGHT);
		zassert_equal(err, 0, "bt_pacs_set_location failed: %d", err);
	}

	if (IS_ENABLED(CONFIG_BT_PAC_SNK)) {
		err = bt_pacs_cap_register(BT_AUDIO_DIR_SINK, &test_snk_cap);
		zassert_equal(err, 0, "bt_pacs_cap_register failed: %d", err);

		err = bt_pacs_set_supported_contexts(BT_AUDIO_DIR_SINK,
						     BT_AUDIO_CONTEXT_TYPE_MEDIA);
		zassert_true(err == 0 || err == -EALREADY,
			     "Unexpected set_supported_contexts err %d", err);

		err = bt_pacs_set_available_contexts(BT_AUDIO_DIR_SINK,
						     BT_AUDIO_CONTEXT_TYPE_UNSPECIFIED);
		zassert_equal(err, 0, "bt_pacs_set_available_contexts failed: %d", err);
	}

	err = bt_pacs_unregister();
	zassert_equal(err, 0, "bt_pacs_unregister failed: %d", err);

	/* Calls while unregistered must fail and must not overwrite stored values. */
	if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
		err = bt_pacs_set_location(BT_AUDIO_DIR_SINK, BT_AUDIO_LOCATION_FRONT_LEFT);
		zassert_equal(err, -ENOENT, "Expected -ENOENT, got %d", err);
	}

	err = bt_pacs_register(&pacs_param);
	zassert_equal(err, 0, "bt_pacs_register failed: %d", err);

	if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
		err = bt_pacs_get_location(BT_AUDIO_DIR_SINK, &location);
		zassert_equal(err, 0, "bt_pacs_get_location failed: %d", err);
		zassert_equal(location, BT_AUDIO_LOCATION_FRONT_RIGHT,
			      "Location was not preserved across re-register");
	}

	if (IS_ENABLED(CONFIG_BT_PAC_SNK)) {
		bt_pacs_cap_foreach(BT_AUDIO_DIR_SINK, count_cap_cb, &cap_count);
		zassert_equal(cap_count, 1U, "Registered capability was not preserved");
		zassert_equal(bt_pacs_get_available_contexts(BT_AUDIO_DIR_SINK),
			      BT_AUDIO_CONTEXT_TYPE_UNSPECIFIED);

		err = bt_pacs_cap_unregister(BT_AUDIO_DIR_SINK, &test_snk_cap);
		zassert_equal(err, 0, "bt_pacs_cap_unregister failed: %d", err);
	}
}

static K_THREAD_STACK_DEFINE(worker_stack, CONFIG_ZTEST_STACK_SIZE);
static struct k_thread worker_thread;

static void pacs_concurrent_worker(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	for (int i = 0; i < 100; i++) {
		if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
			enum bt_audio_location loc;
			enum bt_audio_location target = ((i % 2) == 0)
								? BT_AUDIO_LOCATION_FRONT_LEFT
								: BT_AUDIO_LOCATION_FRONT_RIGHT;

			zassert_ok(bt_pacs_set_location(BT_AUDIO_DIR_SINK, target));
			zassert_ok(bt_pacs_get_location(BT_AUDIO_DIR_SINK, &loc));
			zassert_true(loc == BT_AUDIO_LOCATION_FRONT_LEFT ||
				     loc == BT_AUDIO_LOCATION_FRONT_RIGHT);
		}
		if (IS_ENABLED(CONFIG_BT_PAC_SNK)) {
			size_t cap_count = 0U;

			bt_pacs_cap_foreach(BT_AUDIO_DIR_SINK, count_cap_cb, &cap_count);
			(void)bt_pacs_get_available_contexts(BT_AUDIO_DIR_SINK);
		}
		k_yield();
	}
}

static ZTEST(pacs_state_suite, test_pacs_concurrent_api_access)
{
	const struct bt_pacs_register_param pacs_param = PACS_STATE_PARAM(true, true, true, true);
	k_tid_t tid;
	int err;

	err = bt_pacs_register(&pacs_param);
	zassert_equal(err, 0, "bt_pacs_register failed: %d", err);

	if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
		zassert_ok(bt_pacs_set_location(BT_AUDIO_DIR_SINK, BT_AUDIO_LOCATION_FRONT_LEFT));
	}

	tid = k_thread_create(&worker_thread, worker_stack, K_THREAD_STACK_SIZEOF(worker_stack),
			      pacs_concurrent_worker, NULL, NULL, NULL,
			      K_PRIO_PREEMPT(CONFIG_NUM_PREEMPT_PRIORITIES - 1), 0, K_NO_WAIT);

	for (int i = 0; i < 100; i++) {
		if (IS_ENABLED(CONFIG_BT_PAC_SNK)) {
			zassert_ok(bt_pacs_cap_register(BT_AUDIO_DIR_SINK, &test_snk_cap));
			zassert_ok(bt_pacs_set_available_contexts(
				BT_AUDIO_DIR_SINK, BT_AUDIO_CONTEXT_TYPE_UNSPECIFIED));
			zassert_ok(bt_pacs_cap_unregister(BT_AUDIO_DIR_SINK, &test_snk_cap));
		}
		if (IS_ENABLED(CONFIG_BT_PAC_SNK_LOC)) {
			enum bt_audio_location loc;

			zassert_ok(bt_pacs_get_location(BT_AUDIO_DIR_SINK, &loc));
		}
		k_yield();
	}

	zassert_ok(k_thread_join(tid, K_SECONDS(5)));
}
