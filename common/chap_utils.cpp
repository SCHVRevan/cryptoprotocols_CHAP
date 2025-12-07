#include "chap_utils.h"

string CHAPUtils::computeMD5(const string& data) {
    unsigned char digest[MD5_DIGEST_LENGTH];
    MD5(reinterpret_cast<const unsigned char*>(data.c_str()), data.length(), digest);
    
    stringstream ss;
    ss << hex << setfill('0');
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        ss << setw(2) << static_cast<unsigned int>(digest[i]);
    }
    return ss.str();
}
