#ifndef MESSAGING_H
#define MESSAGING_H

#include <iostream>

#define SOFA_UNUSED(A)

#define msg_error(A) std::cerr << "Error: " << A

#define msg_info(A) std::cout << "Info: " << A

#define msg_warning(A) std::cout << "Warning: " << A

#define msgendl std::endl
#endif // MESSAGING_H
