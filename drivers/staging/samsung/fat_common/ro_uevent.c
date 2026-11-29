// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2012 Samsung Electronics Co., Ltd.
 *             http://www.samsung.com/
 */

#include <linux/fat_common.h>
#include <linux/kobject.h>
#include <linux/slab.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/fs.h>
#include "internal.h"

#ifdef CONFIG_PROC_STLOG
#include <linux/fslog.h>
#define ST_LOG(fmt, ...) fslog_stlog(fmt, ##__VA_ARGS__)
#else
#define ST_LOG(fmt, ...)
#endif

#define STLOG_PREFIX "%s (%s[%d:%d]): "

/* /sys/fs/fat/uevent is used for all external filesystems */
static struct kset *fat_kset;
static struct kobject *fs_uevent_kobj;

void fs_ro_uevent(struct super_block *sb, const char *prefix)
{
	dev_t bd_dev = sb->s_dev;

	char major[16], minor[16];
	char *envp[] = { major, minor, NULL };

	snprintf(major, sizeof(major), "MAJOR=%d", MAJOR(bd_dev));
	snprintf(minor, sizeof(minor), "MINOR=%d", MINOR(bd_dev));

	if (!fs_uevent_kobj)
		return;

	kobject_uevent_env(fs_uevent_kobj, KOBJ_CHANGE, envp);

	ST_LOG(STLOG_PREFIX "Filesystem has been set read-only (uevent triggered)\n",
	       prefix, sb->s_id, MAJOR(bd_dev), MINOR(bd_dev));
}

static void fs_uevent_release(struct kobject *kobj)
{
	kfree(kobj);
}

static const struct kobj_type fs_uevent_ktype = {
	.release = fs_uevent_release,
	.sysfs_ops = &kobj_sysfs_ops,
};

static int __init fs_uevent_init(struct kset *fat_kset)
{
	struct kobject *kobj;
	int err;

	kobj = kzalloc(sizeof(*kobj), GFP_KERNEL);
	if (!kobj)
		return -ENOMEM;

	kobj->kset = fat_kset;

	err = kobject_init_and_add(kobj, &fs_uevent_ktype,
				   NULL, "uevent");
	if (err) {
		kobject_put(kobj);
		return err;
	}

	fs_uevent_kobj = kobj;
	return 0;
}

static void __exit fs_uevent_uninit(void)
{
	kobject_put(fs_uevent_kobj);
	fs_uevent_kobj = NULL;
}

int __init fs_ro_uevent_init(void)
{
	int err;

	fat_kset = kset_create_and_add("fat", NULL, fs_kobj);
	if (!fat_kset) {
		pr_err("Failed to create fat_kset for fs_ro_uevent\n");
		return -ENOMEM;
	}

	err = fs_uevent_init(fat_kset);
	if (err) {
		pr_err("Unable to create fs-ro-uevent kobj\n");
		kset_unregister(fat_kset);
		fat_kset = NULL;
		return err;
	}

	return 0;
}

void __exit fs_ro_uevent_exit(void)
{
	fs_uevent_uninit();

	if (fat_kset) {
		kset_unregister(fat_kset);
		fat_kset = NULL;
	}
}
