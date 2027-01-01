// The private tokenizer calls that macOS answers with CoreNLP's tokenizer.
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>

extern CFIndex _CFStringTokenizerTokenize(CFStringTokenizerRef, CFIndex, CFRange *, CFOptionFlags *);
extern CFStringRef _CFStringTokenizerCreateCurrentTokenLemma(CFStringTokenizerRef);
extern long _CFStringTokenizerGetCurrentTokenPartOfSpeech(CFStringTokenizerRef);

static void text(const char *name, CFStringRef s) {
	char buffer[200] = "(null)";
	if (s) CFStringGetCString(s, buffer, sizeof buffer, kCFStringEncodingUTF8);
	printf("%s %s\n", name, buffer);
}

static void run(const char *label, CFStringRef string, CFRange range, const char *language) {
	CFStringRef identifier = CFStringCreateWithCString(NULL, language, kCFStringEncodingUTF8);
	CFLocaleRef locale = CFLocaleCreate(NULL, identifier);
	CFStringTokenizerRef t = CFStringTokenizerCreate(NULL, string, range, kCFStringTokenizerUnitWord, locale);
	CFRange ranges[32];
	CFOptionFlags types[32];
	CFIndex n = _CFStringTokenizerTokenize(t, 32, ranges, types);
	printf("%s tokenize %ld\n", label, (long)n);
	for (CFIndex i = 0; i < n && i < 32; i++)
		printf("%s token %ld %ld %lu\n", label, (long)ranges[i].location, (long)ranges[i].length, (unsigned long)types[i]);
	CFStringTokenizerGoToTokenAtIndex(t, range.location);
	while (CFStringTokenizerGetCurrentTokenRange(t).location != kCFNotFound) {
		CFStringRef lemma = _CFStringTokenizerCreateCurrentTokenLemma(t);
		text(label, lemma);
		if (lemma) CFRelease(lemma);
		printf("%s speech %ld\n", label, _CFStringTokenizerGetCurrentTokenPartOfSpeech(t));
		if (!CFStringTokenizerAdvanceToNextToken(t)) break;
	}
	CFRelease(t);
	CFRelease(locale);
	CFRelease(identifier);
}

int main(void) {
	CFStringRef english = CFSTR("The children were running quickly to 3 bigger houses.");
	run("en", english, CFRangeMake(0, CFStringGetLength(english)), "en");
	run("part", english, CFRangeMake(4, 22), "en");
	CFStringRef japanese = CFStringCreateWithCString(NULL, "私は東京に住んでいます。", kCFStringEncodingUTF8);
	run("ja", japanese, CFRangeMake(0, CFStringGetLength(japanese)), "ja");
	return 0;
}
