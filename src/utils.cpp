#include "utils.h"
#include "proxydevice.h"

// Function to reverse a string
void ReverseString(char *str){
    size_t left = 0;
    size_t right = strlen(str);

    // Swap characters from both ends
    while (left < right){
        right--;

        char temp = str[left];
        str[left] = str[right];
        str[right] = temp;
        left++;
    }
}

const char *digits = "0123456789abcdef";

char *IntToString(int i, char* s, const int base) {
  int current = i;

  if (i == 0) {
    strcpy(s, "0");
    return s;
  }

  char *p = s;

  bool neg = false;

  if (current < 0 && base == 10) {
    current *= -1;
    neg = true;
  }

  while(current) {
    int iDigit = current % base;
    *p++ = digits[iDigit];
    current /= 10;
  }

  if(neg) {
    *p++ = '-';
  }

  if (base == 16) {
    *p++ = 'x';
    *p++ = '0';
  } else if (base == 8) {
    *p++ = '0';
  }

  *p = 0;
  ReverseString(s);

  return s;
  
}

class CStack {
  public:
  CStack() {
    m_SP = 0;
  }

  bool IsEmpty() {
    return m_SP <= 0;
  }

  void Push(void *value) {
    m_Data[m_SP++] = value;
  }

  void PushInt(long i) {
    Push((void *)i);
  }

  void *Pop(void) {
    return m_Data[--m_SP];
  }

  long PopInt(void) {
    return (long)Pop();
  }

  private:
    int m_SP;
    void *m_Data[128];
};
