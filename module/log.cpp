#include "core/memory.hpp"
#include "core/module.hpp"
#include "core/opcode.hpp"
#include "core/tool.hpp"
#include "module/log.hpp"

namespace log_ops {
 void push(string text, bool is_error = false, u8 severity = 0, bool is_flush = false) {
  // map pointer
  using namespace memory::vm::global::log;
  fpu& head = is_error ? error::head : output::head;
  fpu& neck = is_error ? error::neck : output::neck;
  fpu& tail = is_error ? error::tail : output::tail;
  octo* data = is_error ? error::data : output::data;

  // snap severity to floor 0, 1, 2, 4, 8
  severity = min(severity, cast(u8, 8));
  severity |= severity >> 1;
  severity |= severity >> 2;
  severity -= severity >> 1;

  u16 head_index = head.i();
  u16 neck_index = neck.i();
  u16 tail_index = tail.i();
  u8 process_digit = '0' + memory::vm::global::process_index.i();
  string tag = string(1, process_digit) + (is_error ? string(1, '0' + severity) : "") + " ";

  if (head_index == neck_index) {text = tag + text;}
  // unfinished write is from different process
  else if (data[neck_index] != process_digit) {
   data[head_index] = '\n';
   neck_index = head_index = (head_index + 1) % SYSTEM::LOG;
   text = tag + text;
  }

  u32 text_length = text.size();

  // overflow
  if ((head_index - neck_index + SYSTEM::LOG) % SYSTEM::LOG + text_length + 1 >= SYSTEM::LOG) {
   if (head_index != neck_index) {head_index = (head_index + 1) % SYSTEM::LOG;} // new line
   neck_index = head_index;
   text = tag + "log: buffer overflow";
   text_length = text.size();
  }

  bool is_ouroboros = false;
  u32 text_index = 0;
  while (text_index < text_length + 1 || is_ouroboros) {
   if (is_ouroboros) {
    if (data[tail_index] == '\n') {is_ouroboros = false;}
    tail_index = (tail_index + 1) % SYSTEM::LOG;
   }
   else if ((head_index + 1) % SYSTEM::LOG == tail_index) {is_ouroboros = true;}
   else {
    data[head_index] = (text_index < text_length) ? text[text_index] : '\n';
    head_index = (head_index + 1) % SYSTEM::LOG;
    text_index++;
   }
  }

  if (is_flush) {
   // print to stdout
   u16 print_length = (head_index - neck_index + SYSTEM::LOG) % SYSTEM::LOG;
   u16 first_length = min(print_length, cast(u16, SYSTEM::LOG - neck_index));
   cout.write(reinterpret(const char*, &data[neck_index]), first_length);
   if (first_length < print_length) {cout.write(reinterpret(const char*, &data[0]), print_length - first_length);}
   cout.flush();

   head = neck_index = head_index;
  }
  else {head = (head_index + SYSTEM::LOG - 1) % SYSTEM::LOG;}

  neck = neck_index;
  tail = tail_index;
 }

 namespace wrap {
  OPCODE(out, {
   slot_logic slot_text = memory::pop().a();

   string string_text = tool::text::pick(slot_text);

   log_ops::push(string_text);
  })

  OPCODE(output, {
   slot_logic slot_text = memory::pop().a();

   string string_text = tool::text::pick(slot_text);

   log_ops::push(string_text, false, 0, true);
  })

  OPCODE(err, {
   u8 severity = memory::pop().i();
   slot_logic slot_text = memory::pop().a();

   string string_text = tool::text::pick(slot_text);

   log_ops::push(string_text, true, severity);
  })

  OPCODE(error, {
   u8 severity = memory::pop().i();
   slot_logic slot_text = memory::pop().a();

   string string_text = tool::text::pick(slot_text);

   log_ops::push(string_text, true, severity, true);
  })
 }

 MODULE(
  module::add("log", "out", wrap::out, 1);
  module::add("log", "output", wrap::output, 1);
  module::add("log", "err", wrap::err, 2);
  module::add("log", "error", wrap::error, 2);
 )
}