#ifndef CHAP_UTILS_H
#define CHAP_UTILS_H

#include <string>
#include <vector>
#include <iomanip>
#include <stdexcept>
#include <openssl/md5.h>

#include <iostream>

using namespace std;

class CHAPUtils {
public:
    static string computeMD5(const string& data);
};

#endif