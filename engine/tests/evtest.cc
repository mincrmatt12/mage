#include "mage/event/free.h"
#include <iostream>
#include <mage/event/handler.h>
#include <mage/event/source.h>

struct my_awesome_event {
    int thing1, thing2;
};

struct my_boring_event {
    int thing1;
};

struct test_handler1 : mage::event::handler<my_awesome_event> {
    std::string name;

    test_handler1(const std::string& n) : name(n) {}

    void on(const my_awesome_event &e) override {
        std::cout << "test_handler1 " << name << " got: e.thing1: " << e.thing1 << ", e.thing2: " << e.thing2 << "\n";
    }
};

struct test_handler2 : mage::event::handler<my_awesome_event>, mage::event::handler<my_boring_event> {
    std::string name;

    test_handler2(const std::string& n) : name(n) {}

    void on(const my_awesome_event &e) override {
        std::cout << "test_handler2 " << name << " got: e.thing1: " << e.thing1 << ", e.thing2: " << e.thing2 << "\n";
    }

    void on(const my_boring_event &e) override {
        std::cout << "test_handler2 " << name << " got: e.thing1: " << e.thing1 << "\n";
    }
};

int main() {
    test_handler1 h1{"h1"};
    mage::event::source<my_awesome_event> s1;

    s1.register_handler(h1);
    s1.register_handler(*mage::event::make_one_time_handler<my_awesome_event>([](const my_awesome_event& e){
        std::cout << "oth: " << e.thing1 << " " << e.thing2 << "\n";
    }));
    s1.fire(my_awesome_event{3, 4});

    {
        test_handler1 h2{"h2"};
        mage::event::source<my_awesome_event> s2;
        s2.register_handler(h1);
        s2.register_handler(h2);

        s2.fire(my_awesome_event{5, 6});
        s1.fire(my_awesome_event{7, 6});

        s1.register_handler(h2);

        s1.fire(my_awesome_event{8, 6});

        s1.unregister_handler(h2);

        s1.fire(my_awesome_event{9, 6});
        s2.fire(my_awesome_event{10, 6});
    }

    {
        test_handler2 h3{"h3"};
        mage::event::source<my_boring_event> s2;
        s1.register_handler<my_awesome_event>(h3);
        s2.register_handler<my_boring_event>(h3);

        s1.fire(my_awesome_event{15, 6});
        s2.fire(my_boring_event{3});
    }

    s1.fire(my_awesome_event{3, 4});
}
