// SPDX-License-Identifier: GPL-2.0

#include <linux/atomic.h>
#include <linux/cred.h>
#include <linux/export.h>

void kdp_usecount_inc(struct cred *cred);
unsigned int kdp_usecount_dec_and_test(struct cred *cred);
void kdp_set_cred_non_rcu(struct cred *cred, int val);

void kdp_usecount_inc(struct cred *cred)
{
	atomic_long_inc(&cred->usage);
}
EXPORT_SYMBOL(kdp_usecount_inc);

unsigned int kdp_usecount_dec_and_test(struct cred *cred)
{
	return atomic_long_dec_and_test(&cred->usage);
}
EXPORT_SYMBOL(kdp_usecount_dec_and_test);

void kdp_set_cred_non_rcu(struct cred *cred, int val)
{
	cred->non_rcu = val;
}
EXPORT_SYMBOL(kdp_set_cred_non_rcu);
