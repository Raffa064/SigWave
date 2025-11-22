run_test() {
 ./main 
  
  if [ $? -ne 0 ]; then
    gdb ./main
  fi
}


gcc main.c array.c -o main -lraylib -lm -g && run_test
