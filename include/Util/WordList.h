#ifndef GITEN_UTIL_WORDLIST_H
#define GITEN_UTIL_WORDLIST_H

#include <rva.h>

#include <Ints.h>

#include <stddef.h>

typedef struct WordList {
    i16 count;
    i16* words;
} WordList;

#define InitEmptyWordList(list)                                                                    \
    do {                                                                                           \
        (list)->count = 0;                                                                         \
        (list)->words = NULL;                                                                      \
    } while (0)

static __inline i16 GetWordCount(const WordList* list) {
    return list->count;
}

static __inline i16* GetWordArray(const WordList* list) {
    return list->words;
}

static __inline i16 GetWord(const WordList* list, i16 index) {
    return list->words[index];
}

#define SetWord(list, index, value) ((list)->words[index] = (value))

void InitWordList(WordList* list, i16 count);

void FreeWordList(WordList* list);

void RecreateWordList(WordList* list, i16 count);

#define WORD_NONE (-1)
#define WORD_LAST (-1)

i16 FindWord(const WordList* list, i16 word);

#define ContainsWord(list, word) (FindWord((list), (word)) >= 0)

void MoveWord(WordList* list, i16 from, i16 to);

i16 RemoveWord(WordList* list, i16 word);

i16* CopyWordArray(const i16* words, i16 count);

void StripZeroWords(WordList* list);

#endif
