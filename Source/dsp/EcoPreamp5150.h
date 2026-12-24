#pragma once
// Included from FullPreamp5150.h inside namespace vamp, after Front5150 and
// stageDC5150. The three two-triode DK networks are only used in Eco mode.
//
// Partition at R6 / C2 (470k series feed) and R32 / C57 (1M series feed).
// Each upstream network retains the linear load at the boundary, and receives
// the previous sample's equivalent nonlinear grid/Miller loading from the
// downstream network. The downstream network receives the upstream plate
// voltage in the current sample. Thus all six actual tube models, their
// local feedback and reactive states remain; only backward intergroup
// coupling is evaluated one oversampled sample later. No profiling/capture.
class EcoPreamp5150
{
    static constexpr int G = DKCircuit::GND;
    struct Boundary
    {
        int cap = -1, src = -1, rnode = -1, grid = -1;
        double resistance = 0.0, leak = 0.0;
    };

    // Replica of the boundary's series RC and grid leak. The ideal source
    // represents the downstream grid current / capacitive loading, not an
    // independent signal. Its resistance is the actual equivalent grid leak.
    static Boundary addLoad(TriodeNetwork<2>& net, int plate, double r, double rg, double cap)
    {
        auto& d = net.dk;
        const int n = d.addNode(), g = d.addNode();
        Boundary b; b.resistance = r; b.leak = rg;
        d.addR(plate, n, r);
        b.cap = d.addC(n, g, cap);
        b.src = d.addSource(g, rg);
        return b;
    }

    // Same series impedance at the downstream input; the resistor and
    // capacitor commute in this two-terminal branch. Mark the two nodes
    // required to compute the load seen by the preceding group.
    static Boundary addInput(TriodeNetwork<2>& net, int grid, double r, double rg, double cap)
    {
        auto& d = net.dk;
        Boundary b; b.resistance = r; b.leak = rg;
        b.rnode = d.addNode(); b.grid = grid;
        b.src = d.addSource(b.rnode, r, true);
        b.cap = d.addC(b.rnode, grid, cap);
        d.addR(grid, G, rg, true);
        d.markOutput(b.rnode); d.markOutput(grid);
        return b;
    }

    // KCL: Iseries = Vgrid/Rgrid + Inonlinear. The Thevenin voltage of the
    // grid-leak branch is Vgrid - Rgrid*Iseries = -Rgrid*Inonlinear.
    // Using it one sample later keeps the strong local tube feedback
    // implicit in each small solve while avoiding a six-tube Newton matrix.
    static double reverseLoad(const TriodeNetwork<2>& net, const Boundary& b, double drive)
    {
        const double current = (drive - net.dk.nodeV(b.rnode)) / b.resistance;
        const double feedback = net.dk.nodeV(b.grid) - b.leak * current;
        return std::isfinite(feedback) ? std::clamp(feedback, -500.0, 500.0) : 0.0;
    }

public:
    TriodeNetwork<2> head, middle, tail;
    Front5150<2> front;

    explicit EcoPreamp5150(int channel, bool diagnostics)
    {
        const bool lead = channel == channel5150::Lead;
        const double rg = lead ? 1e6 : 1.0 / (1.0 / 1e6 + 1.0 / 220e3);
        for (auto* circuit : { &head, &middle, &tail })
        {
            for (int t = 0; t < 2; ++t) circuit->tubeNodes(t);
            circuit->setEcoMode(true);
            circuit->setEcoStepTolerance(1.2);
            circuit->setRetryCurrentOnAcceptedSolve(true);
        }

        // V1A / V1B with both pre-gain networks and the original relays.
        front.build(head, channel);
        headLoad = addLoad(head, head.tube[1].p, 470e3, rg, 22e-9);
        head.dk.markOutput(head.tube[1].p);
        head.addMillerAndOutputs(diagnostics); head.addPorts();

        // V2A cold clipper and V2B, including their common interstage
        // network, cathode bypass and downstream nominal load.
        {
            auto& d = middle.dk;
            const auto& a = middle.tube[0]; const auto& b = middle.tube[1];
            midInput = addInput(middle, a.g, 470e3, rg, 22e-9);
            srcB2 = d.addSource(a.p, 100e3, true); d.addR(a.k, G, 39e3, true);
            const int nC1 = d.addNode();
            cC1 = d.addC(a.p, nC1, 22e-9); cC48 = d.addC(nC1, G, 1e-9);
            d.addR(nC1, G, 330e3, true); d.addR(nC1, b.g, 220e3, true);
            srcB3 = d.addSource(b.p, 220e3, true); d.addR(b.k, G, 1.82e3);
            cK3 = d.addC(b.k, G, 1e-6);
            midLoad = addLoad(middle, b.p, 1e6, 100e3, 22e-9);
            d.markOutput(b.p);
            middle.addMillerAndOutputs(diagnostics); middle.addPorts();
        }

        // V5B / V5A. R88 feedback and the tone-stack feed load remain in
        // the same simultaneous nonlinear solve.
        {
            auto& d = tail.dk;
            const auto& b = tail.tube[0]; const auto& a = tail.tube[1];
            tailInput = addInput(tail, b.g, 1e6, 100e3, 22e-9);
            srcB4 = d.addSource(b.p, 220e3, true); d.addR(b.k, G, 2.2e3, true);
            const int nR87 = d.addNode();
            d.addR(b.p, nR87, 1e6, true); cC56 = d.addC(nR87, a.g, 22e-9);
            d.addR(a.g, G, 1e6, true);
            srcB5 = d.addSource(a.p, 100e3, true); d.addR(a.k, G, 2.2e3, true);
            nOut = d.addNode();
            cC58 = d.addC(a.p, nOut, 22e-9); d.addR(nOut, a.g, 1e6, true);
            const int ts = d.addNode(), c = d.addNode();
            rLoad = d.addR(nOut, ts, 470e3); d.addR(ts, G, 33e3);
            cC59 = d.addC(ts, c, 10e-9); d.addR(c, G, 47e3);
            tail.addMillerAndOutputs(diagnostics); d.markOutput(nOut); tail.addPorts();
        }
    }

    void configure(double vb1, double vb2, double fs, bool v5aLoad, double r18)
    {
        setRails(vb1, vb2);
        if (front.rR18 >= 0) head.dk.setR(front.rR18, r18);
        tail.dk.setR(rLoad, v5aLoad ? 470e3 : 1e12);
        const double rp[6] = {220e3, 100e3, 100e3, 220e3, 220e3, 100e3};
        const double rk[6] = {1.82e3, 1.82e3, 39e3, 1.82e3, 2.2e3, 2.2e3};
        double vk[6], vp[6];
        for (int t = 0; t < 6; ++t)
            stageDC5150(t < 3 ? v1 : v2, rp[t], rk[t], fs, vk[t], vp[t]);
        idleP1 = vp[1]; idleP2 = vp[3];
        auto init = [&](TriodeNetwork<2>& net, int t)
        {
            const double k[2] = {vk[t], vk[t+1]}, p[2] = {vp[t], vp[t+1]};
            net.dk.prepare(fs); net.initDC(k, p, fs);
        };
        init(head, 0); init(middle, 2); init(tail, 4);
        front.setIdleCaps(head.dk, vk, vp);
        head.dk.setCapVoltage(headLoad.cap, vp[1]);
        middle.dk.setCapVoltage(midInput.cap, vp[1]);
        middle.dk.setCapVoltage(cC1, vp[2]);
        middle.dk.setCapVoltage(cK3, vk[3]);
        middle.dk.setCapVoltage(midLoad.cap, vp[3]);
        tail.dk.setCapVoltage(tailInput.cap, vp[3]);
        tail.dk.setCapVoltage(cC56, vp[4]);
        tail.dk.setCapVoltage(cC58, vp[5]);
        feedback1 = feedback2 = lastIn = out = 0.0;
        p1 = idleP1; p2 = idleP2;
        double u[4]{};
        headInputs(0.0, u); head.saveIdle(4, u);
        middleInputs(p1, u); middle.saveIdle(4, u);
        tailInputs(p2, u); tail.saveIdle(3, u);
    }

    void setGainPots(double l, double r) { front.setPots(head.dk, l, r); }
    void setBright(bool on) { front.setBright(head.dk, on); }
    void setNoise(bool on, unsigned long long seed)
    {
        head.setNoise(on, seed); middle.setNoise(on, seed + 941);
        tail.setNoise(on, seed + 6827);
    }
    void setReferencePrecision(bool on)
    { head.setReferencePrecision(on); middle.setReferencePrecision(on); tail.setReferencePrecision(on); }
    void setTubeVariation(int t, double i, double m) { network(t / 2).setTubeVariation(t % 2, i, m); }
    void setRails(double a, double b) { v1 = a; v2 = b; }

    double process(double input)
    {
        if (std::isfinite(input)) lastIn = input;
        double u[4]{};
        headInputs(lastIn, u);
        if (head.solve(u)) p1 = head.dk.nodeV(head.tube[1].p);
        middleInputs(p1, u);
        if (middle.solve(u))
        {
            p2 = middle.dk.nodeV(middle.tube[1].p);
            feedback1 = reverseLoad(middle, midInput, u[midInput.src]);
        }
        tailInputs(p2, u);
        if (tail.solve(u))
        {
            out = tail.dk.nodeV(nOut);
            feedback2 = reverseLoad(tail, tailInput, u[tailInput.src]);
        }
        return out;
    }

    double current(int t) const { return network(t / 2).plateCurrent(t % 2); }
    double getVk(int t) const { const auto& n = network(t / 2); return n.dk.nodeV(n.tube[t % 2].k); }
    double getVp(int t) const { const auto& n = network(t / 2); return n.dk.nodeV(n.tube[t % 2].p); }
    double railCurrent1() const { return current(0) + current(1) + current(2); }
    double railCurrent2() const { return current(3) + current(4) + current(5); }
    long long failures() const { return head.statFailures + middle.statFailures + tail.statFailures; }

    void reset()
    {
        head.resetToIdle(); middle.resetToIdle(); tail.resetToIdle();
        lastIn = out = feedback1 = feedback2 = 0.0;
        p1 = idleP1; p2 = idleP2;
    }

    // Preserve both replicas of each boundary capacitor, along with all
    // tube histories and the backward-load estimate. No allocation here.
    void warmFrom(const EcoPreamp5150& o)
    {
        reset();
        front.copyCaps(head.dk, o.front, o.head.dk);
        for (int k = 0; k < 3; ++k)
            for (int t = 0; t < 2; ++t) network(k).copyTube(t, o.network(k), t);
        head.dk.setCapState(headLoad.cap, o.head.dk.getCapState(o.headLoad.cap));
        const int a[] = {midInput.cap, cC1, cC48, cK3, midLoad.cap};
        const int b[] = {o.midInput.cap, o.cC1, o.cC48, o.cK3, o.midLoad.cap};
        for (int k = 0; k < 5; ++k) middle.dk.setCapState(a[k], o.middle.dk.getCapState(b[k]));
        const int c[] = {tailInput.cap, cC56, cC58, cC59};
        const int d[] = {o.tailInput.cap, o.cC56, o.cC58, o.cC59};
        for (int k = 0; k < 4; ++k) tail.dk.setCapState(c[k], o.tail.dk.getCapState(d[k]));
        lastIn = o.lastIn; out = o.out; p1 = o.p1; p2 = o.p2;
        feedback1 = o.feedback1; feedback2 = o.feedback2;
    }

    // CLEAN has the same V1A/V1B front and C2. Both C2 replicas in Eco
    // must inherit that charge on a channel change (not just the head).
    template<int N>
    void fromClean(const Front5150<N>& f, const TriodeNetwork<N>& n, int c2, double v)
    {
        reset();
        front.copyCaps(head.dk, f, n.dk);
        head.dk.setCapState(headLoad.cap, n.dk.getCapState(c2));
        middle.dk.setCapState(midInput.cap, n.dk.getCapState(c2));
        for (int t = 0; t < 2; ++t) head.copyTube(t, n, t);
        lastIn = v;
    }
    template<int N>
    void toClean(Front5150<N>& f, TriodeNetwork<N>& n, int c2, double& v) const
    {
        f.copyCaps(n.dk, front, head.dk);
        n.dk.setCapState(c2, head.dk.getCapState(headLoad.cap));
        for (int t = 0; t < 2; ++t) n.copyTube(t, head, t);
        v = lastIn;
    }

    // Native fault tests address each actual subnetwork, not the inactive
    // full circuit. Never called by the production audio path.
    TriodeNetwork<2>& network(int section) { return section == 0 ? head : section == 1 ? middle : tail; }
    const TriodeNetwork<2>& network(int section) const { return section == 0 ? head : section == 1 ? middle : tail; }

private:
    void headInputs(double in, double* u) const
    { u[front.srcIn] = in; u[front.srcB[0]] = v1; u[front.srcB[1]] = v1; u[headLoad.src] = feedback1; }
    void middleInputs(double plate, double* u) const
    { u[midInput.src] = plate; u[srcB2] = v1; u[srcB3] = v2; u[midLoad.src] = feedback2; }
    void tailInputs(double plate, double* u) const
    { u[tailInput.src] = plate; u[srcB4] = v2; u[srcB5] = v2; }

    Boundary headLoad, midInput, midLoad, tailInput;
    int srcB2 = -1, srcB3 = -1, srcB4 = -1, srcB5 = -1;
    int cC1 = -1, cC48 = -1, cK3 = -1, cC56 = -1, cC58 = -1, cC59 = -1, rLoad = -1, nOut = -1;
    double v1 = 305.7, v2 = 322.1, p1 = 0.0, p2 = 0.0, idleP1 = 0.0, idleP2 = 0.0;
    double lastIn = 0.0, out = 0.0, feedback1 = 0.0, feedback2 = 0.0;
};
