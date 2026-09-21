// Auto-generated TinyML Random Forest: model2_adaptive_fragmentation
#pragma once
#include <stdint.h>

typedef struct { int16_t feature; float threshold; int16_t left; int16_t right; int16_t value; } Model2TinyMLNode;
#define MODEL2_N_TREES 10

static const Model2TinyMLNode model2_adaptive_fragmentation_tree_0[] = {
  {1, 8.04732561, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {4, 0.0100034368, 3, 4, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_1[] = {
  {5, 3.11338711, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {4, 0.010003068, 3, 4, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_2[] = {
  {4, 0.0999113806, 1, 4, -1},
  {4, 0.010003068, 2, 3, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 0},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_3[] = {
  {5, 3.11338711, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {3, 1.511355e-05, 3, 6, -1},
  {4, 0.00999480905, 4, 5, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 1},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_4[] = {
  {5, 3.11338711, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {2, 3.94973285e-05, 3, 10, -1},
  {2, 2.1126807e-05, 4, 7, -1},
  {1, 17.1016636, 5, 6, -1},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 1},
  {1, 19.5528049, 8, 9, -1},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 2},
  {4, 0.0100009446, 11, 12, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_5[] = {
  {1, 8.04732561, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {5, 7.73871374, 3, 4, -1},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 2},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_6[] = {
  {4, 0.0999937467, 1, 4, -1},
  {4, 0.0100009446, 2, 3, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 0},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_7[] = {
  {5, 3.11341345, 1, 2, -1},
  {-2, 0, -1, -1, 0},
  {4, 0.0099955909, 3, 4, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_8[] = {
  {4, 0.100028839, 1, 6, -1},
  {3, 1.71510246e-05, 2, 5, -1},
  {4, 0.0100034308, 3, 4, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 0},
};
static const Model2TinyMLNode model2_adaptive_fragmentation_tree_9[] = {
  {4, 0.100030676, 1, 4, -1},
  {4, 0.0100009446, 2, 3, -1},
  {-2, 0, -1, -1, 2},
  {-2, 0, -1, -1, 1},
  {-2, 0, -1, -1, 0},
};
static const Model2TinyMLNode* model2_adaptive_fragmentation_trees[MODEL2_N_TREES] = {
  model2_adaptive_fragmentation_tree_0,
  model2_adaptive_fragmentation_tree_1,
  model2_adaptive_fragmentation_tree_2,
  model2_adaptive_fragmentation_tree_3,
  model2_adaptive_fragmentation_tree_4,
  model2_adaptive_fragmentation_tree_5,
  model2_adaptive_fragmentation_tree_6,
  model2_adaptive_fragmentation_tree_7,
  model2_adaptive_fragmentation_tree_8,
  model2_adaptive_fragmentation_tree_9,
};

static inline int model2_adaptive_fragmentation_predict_one(const float x[]) {
    int votes[8] = {0};
    for (int t=0; t<MODEL2_N_TREES; ++t) {
        const Model2TinyMLNode* n=model2_adaptive_fragmentation_trees[t];
        int node=0;
        while(n[node].feature>=0) {
            int f=n[node].feature;
            node=(x[f]<=n[node].threshold)?n[node].left:n[node].right;
        }
        if(n[node].value>=0 && n[node].value<8) votes[n[node].value]++;
    }
    int best=0;
    for(int i=1;i<8;i++) if(votes[i]>votes[best]) best=i;
    return best;
}
