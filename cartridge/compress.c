#include "compress.h"
#include <stdlib.h>
#include <string.h>

/* 4096 bytes divided between preceding bytes and the upcoming match. */
enum { LOOKAHEAD = 18, WINDOW = 4096-LOOKAHEAD };

typedef struct Node {
  const uint8_t *key;
  struct Node **link, *child[2];
} Node;

typedef struct {
  Node *root[256], nodes[WINDOW+1];
  uint8_t bytes[];
} Dictionary;

typedef struct { unsigned length, distance; } Match;

static void attach(Node **link, Node *node) {
  *link = node;
  if(node) node->link = link;
}

/* Replace a node with its predecessor when both branches exist.
 * The tree shape determines which of two equal matches wins. */
static void remove_node(Node *node) {
  if(!node->link) return;
  Node *left = node->child[0], *right = node->child[1];
  if(!left || !right) {
    attach(node->link, left ? left : right);
  } else {
    Node *prior = left;
    while(prior->child[1]) prior = prior->child[1];
    if(prior != left) {
      attach(prior->link, prior->child[0]);
      attach(&prior->child[0], left);
    }
    attach(&prior->child[1], right);
    attach(node->link, prior);
  }
}

static Match insert(Dictionary *dict, unsigned at) {
  Node *node = &dict->nodes[at % (WINDOW+1)];
  remove_node(node);
  const uint8_t *key = dict->bytes+at;
  *node = (Node){.key=key};
  Node **link = &dict->root[key[0]];
  Match best = {0};
  while(*link) {
    Node *other = *link;
    unsigned length = 1;
    while(length < LOOKAHEAD && key[length] == other->key[length]) length++;
    if(length > best.length) best = (Match){length, key-other->key};
    if(length == LOOKAHEAD) {
      /* A full match supersedes the older occurrence. */
      attach(&node->child[0], other->child[0]);
      attach(&node->child[1], other->child[1]);
      other->link = NULL;
      break;
    }
    link = &other->child[key[length] > other->key[length]];
  }
  attach(link, node);
  return best;
}

size_t pack_graphics(const uint8_t *data, size_t length, uint8_t *output) {
  if(!data || !length || length > UINT16_MAX || !output) return 0;
  Dictionary *dict = calloc(1, sizeof *dict + 2*LOOKAHEAD + length);
  if(!dict) return 0;
  memcpy(dict->bytes+LOOKAHEAD, data, length);
  output[0] = length;
  output[1] = length>>8;
  /* At EOF the unfilled lookahead retains the previous lap of the
   * 4 KiB ring. These bytes break ties before the final match is
   * shortened to the actual number of bytes left in the input. */
  if(length >= WINDOW+LOOKAHEAD)
    memcpy(dict->bytes+LOOKAHEAD+length, data+length-(WINDOW+LOOKAHEAD), LOOKAHEAD);
  unsigned cursor = 0;
  size_t used = 2;
  for(unsigned i = LOOKAHEAD; i > 0; i--) insert(dict, i-1);
  while(cursor < length) {
    size_t flags = used++;
    output[flags] = 0;
    for(unsigned bit = 1; bit <= 128 && cursor < length; bit *= 2) {
      Match match = insert(dict, cursor+LOOKAHEAD);
      if(match.length > length-cursor) match.length = length-cursor;
      if(match.length < 3) {
        output[flags] |= bit;
        output[used++] = data[cursor++];
      } else {
        unsigned token = match.distance*16 + match.length-3;
        output[used++] = token;
        output[used++] = token >> 8;
        for(unsigned i = 1; i < match.length; i++) insert(dict, cursor+LOOKAHEAD+i);
        cursor += match.length;
      }
    }
  }
  free(dict);
  return used;
}
