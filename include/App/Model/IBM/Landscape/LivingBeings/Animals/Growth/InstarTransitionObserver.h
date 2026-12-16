#ifndef INSTAR_TRANSITION_OBSERVER_H_
#define INSTAR_TRANSITION_OBSERVER_H_

class Instar;

class InstarTransitionObserver
{
public:
	virtual ~InstarTransitionObserver() = default;

	virtual void beforeInstarChange() = 0;
	virtual void onInstarChanged(const Instar& newInstar) = 0;
	virtual void afterInstarChange() = 0;
};

#endif
