/* SPDX-License-Identifier: BSD-2-Clause */
/* arrays, dictionaries, sets, bags, heaps, bit vectors, trees */
#include "t.h"
static CFComparisonResult cmp(const void *a, const void *b, void *c) { return CFStringCompare(a, b, 0); }
static void show(const void *v, void *c) { out(c, "%s", cs(v)); }
static void showkv(const void *k, const void *v, void *c) { out(c, "%s %s", cs(k), cs(v)); }
int main(void)
{
	start();
	const void *w[] = { S("pear"), S("apple"), S("fig"), S("kiwi"), S("date"), S("banana"), S("apple") };
	CFIndex n = sizeof w / sizeof *w;
	CFMutableArrayRef a = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
	for (CFIndex i = 0; i < n; i++) CFArrayAppendValue(a, w[i]);
	out("first", "%ld last %ld count %ld contains %d", (long)CFArrayGetFirstIndexOfValue(a, CFRangeMake(0, n), S("apple")), (long)CFArrayGetLastIndexOfValue(a, CFRangeMake(0, n), S("apple")),
	    (long)CFArrayGetCountOfValue(a, CFRangeMake(0, n), S("apple")), CFArrayContainsValue(a, CFRangeMake(0, n), S("nothing")));
	CFArraySortValues(a, CFRangeMake(0, n), cmp, NULL);
	CFArrayApplyFunction(a, CFRangeMake(0, n), show, "sorted");
	out("bsearch", "%ld %ld", (long)CFArrayBSearchValues(a, CFRangeMake(0, n), S("fig"), cmp, NULL), (long)CFArrayBSearchValues(a, CFRangeMake(0, n), S("zz"), cmp, NULL));
	CFArrayExchangeValuesAtIndices(a, 0, n - 1);
	CFArrayRemoveValueAtIndex(a, 1);
	CFArrayInsertValueAtIndex(a, 2, S("ins"));
	CFArrayReplaceValues(a, CFRangeMake(3, 2), w, 1);
	CFArrayApplyFunction(a, CFRangeMake(0, CFArrayGetCount(a)), show, "edited");
	CFMutableDictionaryRef d = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
	for (CFIndex i = 0; i < n; i++) CFDictionaryAddValue(d, w[i], w[n - 1 - i]);
	CFDictionaryReplaceValue(d, S("fig"), S("new"));
	CFDictionaryReplaceValue(d, S("none"), S("new"));
	CFDictionaryRemoveValue(d, S("kiwi"));
	out("dict", "count %ld haskey %d hasvalue %d", (long)CFDictionaryGetCount(d), CFDictionaryContainsKey(d, S("fig")), CFDictionaryContainsValue(d, S("new")));
	/* the order of enumeration is visible to programs (plists, descriptions) */
	CFDictionaryApplyFunction(d, showkv, "dict.order");
	CFMutableSetRef s = CFSetCreateMutable(NULL, 0, &kCFTypeSetCallBacks);
	for (CFIndex i = 0; i < n; i++) CFSetAddValue(s, w[i]);
	out("set", "count %ld member %d", (long)CFSetGetCount(s), CFSetContainsValue(s, S("fig")));
	CFSetApplyFunction(s, show, "set.order");
	CFMutableBagRef bag = CFBagCreateMutable(NULL, 0, &kCFTypeBagCallBacks);
	for (CFIndex i = 0; i < n; i++) CFBagAddValue(bag, w[i]);
	out("bag", "count %ld apple %ld", (long)CFBagGetCount(bag), (long)CFBagGetCountOfValue(bag, S("apple")));
	CFBinaryHeapCallBacks hc = { 0, NULL, NULL, NULL, cmp };
	CFBinaryHeapRef h = CFBinaryHeapCreate(NULL, 0, &hc, NULL);
	for (CFIndex i = 0; i < n; i++) CFBinaryHeapAddValue(h, w[i]);
	while (CFBinaryHeapGetCount(h)) {
		out("heap", "%s", cs(CFBinaryHeapGetMinimum(h)));
		CFBinaryHeapRemoveMinimumValue(h);
	}
	CFMutableBitVectorRef bv = CFBitVectorCreateMutable(NULL, 0);
	CFBitVectorSetCount(bv, 20);
	CFBitVectorSetBitAtIndex(bv, 3, 1);
	CFBitVectorSetBits(bv, CFRangeMake(10, 4), 1);
	CFBitVectorFlipBitAtIndex(bv, 11);
	out("bits", "ones %ld first %ld last %ld", (long)CFBitVectorGetCountOfBit(bv, CFRangeMake(0, 20), 1), (long)CFBitVectorGetFirstIndexOfBit(bv, CFRangeMake(0, 20), 1), (long)CFBitVectorGetLastIndexOfBit(bv, CFRangeMake(0, 20), 1));
	CFTreeContext tc = { 0 };
	CFTreeRef root = CFTreeCreate(NULL, &tc);
	for (int i = 0; i < 3; i++) CFTreeAppendChild(root, CFTreeCreate(NULL, &tc));
	out("tree", "children %ld", (long)CFTreeGetChildCount(root));
	CFArrayRef empty = CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks);
	out("retain", "empty-shared %d count %ld", empty == CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks), (long)CFGetRetainCount(a));
	CFRetain(a);
	out("retain.after", "%ld const %d", (long)CFGetRetainCount(a), CFGetRetainCount(S("x")) > 1000);
	return 0;
}
