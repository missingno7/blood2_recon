// Common LT1 string helper from common_stuff.cpp. The signed char
// promotion, repeated strlen and toupper call are visible at 4d90.
#include <string.h>
#include <ctype.h>

void d3d_StrUpper(char *pStr)
{
	unsigned int i;

	for (i = 0; i < strlen(pStr); i++)
		pStr[i] = toupper(pStr[i]);
}
