#include <iostream>

#include "padsmith/core/AppIdentity.h"

int main()
{
    std::cout << padsmith::core::appName() << std::endl;
    return 0;
}
