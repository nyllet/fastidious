// What fastidious would write for the programs beside this file, in the c++26 standard
// library alone. tools/status.sh compiles it with every compiler it finds, and the first
// one that builds it is the sign that async can resume.

#include <execution>
#include <iostream>
#include <string>
#include <utility>

namespace ex = std::execution;

namespace {
   // asyncio.sleep(0): hand the loop back to whatever else is waiting on it
   ex::task<void> handedBack() {
      auto scheduler = co_await ex::read_env(ex::get_scheduler);
      co_await ex::schedule(scheduler);
   }

   ex::task<int> counted(std::string name, int times) {
      for (int count = 0; count < times; ++count) {
         std::cout << name << ' ' << count << '\n';
         co_await handedBack();
      }
      co_return times;
   }

   ex::task<void> amain() {
      // asyncio.gather
      auto [first, second] = co_await ex::when_all(counted("a", 2), counted("b", 3));
      std::cout << first + second << '\n';
      // asyncio.create_task, awaited later
      ex::counting_scope scope;
      auto scheduler = co_await ex::read_env(ex::get_scheduler);
      auto later = ex::spawn_future(ex::starts_on(scheduler, counted("c", 1)), scope.get_token());
      std::cout << "before\n";
      std::cout << co_await std::move(later) << '\n';
      co_await scope.join();
   }
}

int main() {
   // asyncio.run
   std::this_thread::sync_wait(amain());
}
