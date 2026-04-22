#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {

template<typename T, class Compare = std::less<T>>
class priority_queue {
	struct Node {
		T val;
		Node *left;
		Node *right;
		int npl;
		Node(const T &v) : val(v), left(nullptr), right(nullptr), npl(1) {}
	};

	Node *root = nullptr;
	size_t sz = 0;
	Compare comp;

	static int getNPL(Node *x) { return x ? x->npl : 0; }

	Node *clone(Node *x) {
		if (!x) return nullptr;
		Node *y = new Node(x->val);
		y->left = clone(x->left);
		y->right = clone(x->right);
		y->npl = x->npl;
		return y;
	}

	void destroy(Node *x) {
		if (!x) return;
		destroy(x->left);
		destroy(x->right);
		delete x;
	}

	Node *merge_roots(Node *a, Node *b) {
		if (!a) return b;
		if (!b) return a;
		int cap = 8, n = 0;
		Node **sel = new Node*[cap];
		Node *A = a, *B = b;
		try {
			while (A && B) {
				bool chooseB = false;
				if (comp(A->val, B->val)) chooseB = true; // max-heap: pick larger as parent
				if (chooseB) { Node *tmp = A; A = B; B = tmp; }
				if (n == cap) {
					int newCap = cap * 2;
					Node **nsel = new Node*[newCap];
					for (int i = 0; i < n; ++i) nsel[i] = sel[i];
					delete [] sel;
					sel = nsel; cap = newCap;
				}
				sel[n++] = A;
				A = A->right; // next: merge(A->right, B)
			}
		} catch (...) {
			delete [] sel;
			throw sjtu::runtime_error();
		}
		Node *result = A ? A : B;
		for (int i = n - 1; i >= 0; --i) {
			Node *node = sel[i];
			node->right = result;
			int ln = getNPL(node->left);
			int rn = getNPL(node->right);
			if (ln < rn) { Node *tmp = node->left; node->left = node->right; node->right = tmp; rn = getNPL(node->right); }
			node->npl = rn + 1;
			result = node;
		}
		delete [] sel;
		return result;
	}

public:
	priority_queue() : root(nullptr), sz(0), comp(Compare()) {}

	priority_queue(const priority_queue &other) : root(nullptr), sz(other.sz), comp(other.comp) {
		root = clone(other.root);
	}

	~priority_queue() { destroy(root); root = nullptr; sz = 0; }

	priority_queue &operator=(const priority_queue &other) {
		if (this == &other) return *this;
		Node *newRoot = clone(other.root);
		destroy(root);
		root = newRoot;
		sz = other.sz;
		comp = other.comp;
		return *this;
	}

	const T & top() const {
		if (!root) throw container_is_empty();
		return root->val;
	}

	void push(const T &e) {
		Node *nnode = new Node(e);
		try {
			root = merge_roots(root, nnode);
			++sz;
		} catch (sjtu::runtime_error) {
			delete nnode;
			throw;
		} catch (...) {
			delete nnode;
			throw sjtu::runtime_error();
		}
	}

	void pop() {
		if (!root) throw container_is_empty();
		Node *old = root;
		Node *L = old->left;
		Node *R = old->right;
		try {
			Node *nr = merge_roots(L, R);
			root = nr;
			delete old;
			--sz;
		} catch (sjtu::runtime_error) {
			throw;
		} catch (...) {
			throw sjtu::runtime_error();
		}
	}

	size_t size() const { return sz; }

	bool empty() const { return sz == 0; }

	void merge(priority_queue &other) {
		if (this == &other) return;
		try {
			root = merge_roots(root, other.root);
			sz += other.sz;
			other.root = nullptr;
			other.sz = 0;
		} catch (sjtu::runtime_error) {
			throw;
		} catch (...) {
			throw sjtu::runtime_error();
		}
	}
};

}

#endif
