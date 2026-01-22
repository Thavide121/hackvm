#include<iostream>
#include "unique_label.h"

std::string UniqueLabel::eq_count() {
    std::string count = std::to_string(eq_label_counter);
    eq_label_counter++;
    return count;
}

std::string UniqueLabel::lt_count() {
    std::string count = std::to_string(lt_label_counter);
    lt_label_counter++;
    return count;
}

std::string UniqueLabel::gt_count() {
    std::string count = std::to_string(gt_label_counter);
    gt_label_counter++;
    return count;
}

std::string UniqueLabel::ret_count() {
    std::string count = std::to_string(ret_label_counter);
    ret_label_counter++;
    return count;
}
