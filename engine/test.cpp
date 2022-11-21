#include "data/format.h"
#include "data/pod.h"
#include "data/binary.h"
#include <iostream>
#include <fstream>

// Example polymorphic data type
struct Component {
	virtual ~Component() {};

	virtual int get_weight() = 0;
};

struct Renderer {
	virtual ~Renderer() {};

	virtual int get_code() = 0;
};

struct Vec {
	int x, y;

	MAKE_POD_FRIEND_LOADER(Vec,
		POD_FIELD(x), POD_FIELD(y)
	);
};

struct RendA : Renderer, mage::data::serializable<RendA, Renderer> {
	struct params_t : mage::data::params_base {
		std::string filename = "";
		int width;
		int height;
		double scale;

		params_t() {}
		params_t(const std::string& s, int w, int h, double s2) : filename(s), width(w), height(h), scale(s2) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(filename),
			POD_FIELD(width),
			POD_FIELD(height),
			POD_FIELD(scale)
		);
	} renderer_params;

	RendA(const params_t &p) : renderer_params(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &) const override {
		return std::make_unique<params_t>(renderer_params);
	}

	static std::shared_ptr<RendA> create_from_params(params_t&& p, mage::data::serializer& s) {
		return std::make_shared<RendA>(p);
	}

	int get_code() override {return 2;}
};

static auto rend_a_renderer = mage::data::register_serializable<RendA, Renderer>("game::RendA");

struct CompA : Component, Renderer, mage::data::serializable<CompA, Component, Renderer> {
	struct params_t : mage::data::params_base {
		int a;
		bool b;
		Vec pos;

		params_t() {}
		params_t(int a, bool b) : a(a), b(b) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(a),
			POD_FIELD(b),
			POD_FIELD(pos)
		)
	} x;

	CompA(const params_t& p) : x(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &) const override {
		return std::make_unique<params_t>(x);
	}

	static std::shared_ptr<CompA> create_from_params(params_t&& p, mage::data::serializer& s) {
		return std::make_shared<CompA>(p);
	}

	int get_weight() override {
		return x.a;
	}

	int get_code() override { return 1; }
};

static auto comp_a_component = mage::data::register_serializable<CompA, Component, Renderer>("game::CompA");

struct CompB : Component, mage::data::serializable<CompB, Component> {
	struct params_t : mage::data::params_base {
		int a;
		bool b;
		mage::data::shared_ref<Component> additional;
		mage::data::shared_ref<Renderer> rend;

		params_t() {}
		params_t(int a, bool b) : a(a), b(b) {}

		MAKE_POD_FRIEND_LOADER(params_t,
			POD_FIELD(a),
			POD_FIELD(b),
			POD_FIELD(additional),
			POD_FIELD(rend)
		)
	} x;

	std::shared_ptr<Component> subcomp;
	std::shared_ptr<Renderer> subrend;

	CompB(const params_t& p) : x(p) {}

	std::unique_ptr<mage::data::params_base> serialize(mage::data::serializer &s) const override {
		auto y = std::make_unique<params_t>(x);
		y->additional = subcomp;
		y->rend = subrend;
		return y;
	}

	static std::shared_ptr<CompB> create_from_params(params_t&& p, mage::data::serializer& s) {
		auto res = std::make_shared<CompB>(p);
		res->subcomp = s.resolve_reference(p.additional);
		res->subrend = s.resolve_reference(p.rend);
		return res;
	}

	int get_weight() override {
		std::cout << "\nrenderer has code: " << subrend->get_code() << "\n";
		return x.a + (subcomp ? subcomp->get_weight() : 0);
	}
};

static auto comp_b_component = mage::data::register_serializable<CompB, Component>("game::CompB");

int main() {
   auto compa = std::make_shared<CompA>(CompA::params_t {
   	3, true
   });

   auto renderer2 = std::make_shared<RendA>(RendA::params_t {
   	"asdf",
   	3, 4,
   	6.2
   });

   auto compb1 = CompB(CompB::params_t {123, false});
   auto compb2 = CompB(CompB::params_t {456, true});

   compb1.subrend = compa;
   compb2.subcomp = compa;
   compb2.subrend = renderer2;

   auto serz = mage::data::serializer();
   serz.add_object<Component>(compa.get());
   serz.add_object<Component>(&compb1);
   serz.add_object<Component>(&compb2);
   auto res = serz.write_to();

   //std::ofstream of("test2.bin", std::ios::binary | std::ios::out);
   //auto as_value = mage::data::value_t(std::make_unique<mage::data::collection_node>(std::move(res)));

   //mage::data::write_to_stream(as_value, of);

   //  std::ifstream ifs{"test2.bin"};
   //  auto colnode = mage::data::read_from_stream(std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>());

   //  auto serz = mage::data::serializer();
   //  serz.load_from(colnode.as_subnode<mage::data::collection_node>());

   //  std::vector<std::shared_ptr<Component>> components;
   //  serz.for_all_loaded<Component>([&](const auto& x){components.push_back(x);});

   //  for (auto& x : components) {
   //  	std::cout << "weight: " << x->get_weight() << "\n";
   //  }
}
