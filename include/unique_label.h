#include<iostream>

#ifndef UNIQUE_LABEL
#define UNIQUE_LABEL

class UniqueLabel {
    private:
        int eq_label_counter = 0;
        int gt_label_counter = 0;
        int lt_label_counter = 0;
        int ret_label_counter = 0;
    public:
        std::string eq_count();
        std::string gt_count();
        std::string lt_count();
        std::string ret_count();
};

#endif