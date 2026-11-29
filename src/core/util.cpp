#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>
#include <cstdlib>
// Primitive helper utilities, clamping, and screen control
using namespace std;
static bool blank(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

int clampInt(int val, int minVal, int maxVal)
{ // this function is used to reset the value of  energy if it is less than or more than the min maxx value
    if (val < minVal)
        return minVal;
    else if (val > maxVal)
        return maxVal;
    else
        return val;
}
void trimWhitespace(char *str)
{
    if (str == nullptr) // this condtion is here used to check if the pointer is pointing to a valid array or not if not then to prevent from undefined behaviour
        return;
    int length = 0;
    while (str[length] != '\0') // this loop is used to find the length of the string including whitespace as well
        length++;
    int end = length;
    while (end > 0 && blank(str[end - 1])) // this loop start backward and find if there are any whitespace untill it found a non whitespace
        end--;                               // and count the number of non whitespace charaters
    str[end] = '\0';                         // at the end of while loop we  add null vector at the end of string
    int start = 0;
    while (str[start] != '\0' && blank(str[start])) // this loop only counts num fo whitespacse in start dont remove
        start++;
    if (start > 0)
    {
        for (int i = 0; str[start + i] != '\0'; i++) // in this loop we copy the charter to start
            str[i] = str[start + i];
        str[length - start] = '\0';
    }
}
bool stringEquals(const char *a,const char *b)
{ // this functions is used to check if both these strings are exact same && this const mean that these array cant be modify here
    if (a == nullptr || b == nullptr)
        return false;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i])
            return false;
        i++;
    }
    return true;
}
void printHeader(const char *title) // print header around the title
{
    int length = 0;
    while (title[length] != '\0')
        length++;

    for (int i = 0; i < length + 10; i++)
        cout << "=";
    cout << endl;
    cout << "==" << title << "==";
    for (int i = 0; i < length + 10; i++)
        cout << "=";
    cout << endl;
} // Primitive helper utilities, clamping, and screen control
void clearScreen() {
    // For Windows
    system("cls"); 
}