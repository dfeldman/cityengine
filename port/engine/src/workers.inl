// engine/workers.inl — the worker threads and their tasks. Part of scene.cpp, namespace godot.
// Fixed workers with room for the city builders' deep recursion, started as tasks arrive. Waiting on a task nobody took yet runs it on the spot, so tasks may wait on tasks.
namespace {
constexpr size_t TASK_STACK = 8u << 20; constexpr int MAX_WORKERS = 6;
struct Task { Callable c; int state = 0; };   // 0 queued, 1 running, 2 done
struct Pool { std::mutex mu; std::condition_variable work, done; std::map<int64_t, std::shared_ptr<Task>> tasks; std::vector<std::shared_ptr<Task>> queue; int64_t next = 1; int workers = 0, idle = 0; };
Pool& pool() { static Pool& p = *new Pool; return p; }
void runTask(Pool& p, std::unique_lock<std::mutex>& l, std::shared_ptr<Task> t) { t->state = 1; l.unlock(); t->c.call(); t->c = Callable(); l.lock(); t->state = 2; p.done.notify_all(); }
void* worker(void*) {
  Pool& p = pool(); std::unique_lock<std::mutex> l(p.mu);
  while (true) { p.idle++; p.work.wait(l, [&] { return !p.queue.empty(); }); p.idle--; auto t = p.queue.front(); p.queue.erase(p.queue.begin()); if (t->state == 0) runTask(p, l, t); }
}
}  // namespace
int64_t WorkerThreadPool::add_task(const Callable& c, bool, const String&) {
  Pool& p = pool(); std::lock_guard<std::mutex> g(p.mu); auto t = std::make_shared<Task>(); t->c = c; const int64_t id = p.next++; p.tasks[id] = t; p.queue.push_back(t);
  if (p.idle < (int)p.queue.size() && p.workers < MAX_WORKERS) {
    pthread_t th; pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, TASK_STACK); pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&th, &at, worker, nullptr) == 0) p.workers++; else std::fprintf(stderr, "engine: no worker thread (%d running)\n", p.workers);
    pthread_attr_destroy(&at);
  }
  p.work.notify_one(); return id;
}
Error WorkerThreadPool::wait_for_task_completion(int64_t id) {
  Pool& p = pool(); std::unique_lock<std::mutex> l(p.mu); auto it = p.tasks.find(id); if (it == p.tasks.end()) return ERR_INVALID_PARAMETER; auto t = it->second;
  if (t->state == 0) { p.queue.erase(std::remove(p.queue.begin(), p.queue.end(), t), p.queue.end()); runTask(p, l, t); }
  p.done.wait(l, [&] { return t->state == 2; }); p.tasks.erase(id); return OK;
}
bool WorkerThreadPool::is_task_completed(int64_t id) const { Pool& p = pool(); std::lock_guard<std::mutex> g(p.mu); auto it = p.tasks.find(id); return it == p.tasks.end() || it->second->state == 2; }
