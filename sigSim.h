// Module simulating signals.


/*
    Copyright (C) 2023 Daniel Vallstrom. All rights reserved.

    Unless explicitly acquired and licensed from Licensor under a license
    other than the Reciprocal Public License ("RPL"), the contents of this
    file are subject to the RPL Version 1.1, or subsequent versions as
    allowed by the RPL, and You may not copy or use this file in either
    source code or executable form, except in compliance with the terms
    and conditions of the RPL.

    You should be able to find a copy of the RPL (the "License") in a file
    named LICENSE that should come along with this file; if not, write to
    daniel.vallstrom@gmail.com.

    All software distributed under the License is provided in the hope
    that it will be useful, but WITHOUT ANY WARRANTY; without even the
    implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
    PURPOSE. See the License for more details.
*/


#ifndef sigSim_H
#define sigSim_H


#include <stdbool.h>
#include <stdint.h>



// The default number of rounds of the simulation.
#define DefaultNrOfRounds (100000)

// The default number of signaler classes. 1 means just 1 entity type.
// 2 means that there are 2 types of signalers (e.g. of high and low
// quality). ...
#define DefaultNrOfSignalerClasses (2)

// The default number of signal types. 1 means just 1 signal type.
// 2 means that there are 2 types of signals (e.g. of high and low
// intensity). ...
#define DefaultNrOfSignalClasses (2)

// The default population size.
#define DefaultPop (1000)
/*
#define DefaultPop (2 * DefaultNrOfSignalerClasses *  \
                      DefaultNrOfSignalClasses * 1000)
*/

// The default value of the resource that the receivers have.
#define DefaultResourceValue (1200)

// The default effort spent to break ties in second cooperation cycle.
//   0 means no effort. 1 means a bit. 2 a bit more...
//   Might not be used??
#define DefaultCoopSignal (3)

// The default size difference between receivers and signalers.
#define DefaultRecSigDiff (0)

// How bound to coop2 coop should be by default.
// coopBound*coop[a] >= coop2[a].
//   Might not be used??
//#define DefaultCoopBound (1.1)

// The default probability that entities not gaining the most for a round
// will change (likely in the most promising direction).
#define DefaultChangeProb (0.2)

// The default probability that entities will send a random signal.
#define DefaultRandomSignalProb (0.01)

// The default of how much the cooperation contribution from the responder
// should matter to a coop2 proposer's gain.
//   Set to 0 if you want to turn this off.
//   Not used??
//#define DefaultRespContri (0.25)

// The default value of material returns. Should be 1, meaning linear.
//   0 means log. 1 means linear. 2 means square root. 3 means cube
// root...
#define DefaultReturns (1)


// How often weights should be printed.
#define DefaultPrintFrequency (2)
#define UndefPrintPeriod (0)


#define DefaultWeightPresentation (4)


// What value does one want here??
#define DefaultEvoPress (6)


// The span of the starting weights.
#define DefaultStartSpan (20)


// Types. -------------------------------------------------------------


// A round for simulations.
typedef uint32_t Round;

// The maximum value of the type Round.
#define Round_Max UINT32_MAX

// An undefined round.
//#define UndefRound Round_Max


// Population.
typedef uint16_t Pop;

// The maximum value of the type Pop.
#define Pop_Max UINT16_MAX

// An undefined population.
#define UndefPop Pop_Max


// A measure of cooperation.
//   An unsigned type.
//   c/Coop_Max is the normalized cooperation value.
//   Not used??
//typedef uint8_t Coop;

// The maximum value of the type Coop.
//#define Coop_Max UINT8_MAX

// The default strict upper bound for coop at the start.
//   Relative value compared to lowest; see offset; the real strict
// upper bound is this plus the offset.
//#define CoopMaxAtStart (Coop_Max/4 + 1)


// A measure of signaler or signal quality.
//   An unsigned type.
//   c/Qual_Max is the normalized quality value.
//   To choose one from a set of qualities you can sum over the set
// and see in which bucket a random number less than the sum falls.
typedef uint8_t Qual;

// The maximum value of the type Qual.
#define Qual_Max UINT8_MAX


// A type for signals.
//   An unsigned type.
//   c/Qual_Max is the normalized signal quality value --- if it
// makes sense and is useful. The values could just be arbitrary
// symbols, with no order. But, you could or might want to have
// them ordered.
//typedef uint8_t Sig;

// The maximum value of the type Sig.
//#define Sig_Max UINT8_MAX


// A type for receiver responses to signals.
//   Typically interpreted as a (base) probability,
// p/Resp_Max, for sending the resource, depending
// on the receiver and the signal.
//   Might also be used to measure how a signaler
// feels about a signal.
//   Not used.
//typedef uint8_t Resp;

// The maximum value of the type Resp.
//#define Resp_Max UINT8_MAX


// The cost of actions.
typedef int16_t Cost;

// The maximum value of the type Cost.
#define Cost_Max INT16_MAX


// Type for signal classes.
typedef uint8_t SignalType;

// The maximum value of the type SignalType
#define SignalType_Max UINT8_MAX

// An undefined signal.
#define UndefSignal SignalType_Max


// Type for signaler classes.
typedef uint8_t SignalerType;

// The maximum value of the type SignalerType
#define SignalerType_Max UINT8_MAX

// An undefined signaler.
#define UndefSignaler SignalerType_Max


// Wealth.
//   Should it be of some float type?? That would have better distribution
// and value range. But it might be slower, and more cumbersome --- you
// might want to do bit operations e.g.?
typedef int16_t Wealth;

// The maximum value of the type Wealth.
#define Wealth_Max INT16_MAX
//#define Wealth_Max Coop_Max

// An undefined wealth.
#define UndefWealth Wealth_Max

// The minimum value of the type Wealth.
#define Wealth_Min INT16_MIN


// A type for wealth sums.
typedef int32_t WealthAcc;

// An undefined accumulated wealth.
#define UndefWealthAcc INT32_MAX


// Bin range. Enough to hold 2*Coop_Max. Or just use uint32_t.
// Can be small since coopBins can't be too long.
//   Might not be used.
//typedef uint16_t Bin;



typedef struct Evo_
{
    Cost * * cost;     // The cost for each signaler class and signal type.
                       // Cost * array[nrOfSignalerTypes]
    // The signalers are assumed to be evenly distributed over the cost types
    // except that the first signaler types may have one less signaler;
    // any remainder signalers are last; with last signaler for last type,
    // and so on.


    Qual * * qual;     // A quality or weight measure for each entity and
                       // signal. Qual * array[pop]
                       //   What the entities think about the signals,
                       // based on history.


    Pop * aux;  // An auxiliary array, used for temporary storage.
                // Will contain all receivers, scrambled. [nrOfReceivers]

    Wealth * wealth;   // The wealth for each entity. [pop]

    Wealth * wMax;  // The max guaranteed value, without resource.
                    // [nrOfSignalerTypes]

    Pop    * sMax;  // A signaler for each signaler class with higher gain
                    // than wMax. Not used really.
    SignalType * sTMax;  // The signals from sMax. [nrOfSignalers]

    WealthAcc * wSum;    // The sum of wealth for a signaler class for each
                         // signal.
    Pop * signalCount;   // A count of number of signals for a signaler
                         // class, for each signal. [nrOfSignals]
    SignalType * sSort;  // An auxiliary array used for sorting signals in
                         // a signaler class, wrt fitness. [nrOfSignals]
                         // Not really used.

    //Coop * coop;       // The material cooperation tendency for proposers.
    //Coop * coop2;      // The cooperation tendency for each entity.

    //Pop * coopOrd;     // The population in decreasing coop2 order.
    //Pop * coopBins;    // The first and last positions where coopOrd changes.
                       //   [0..2*Coop_Max]
                       //   UndefPop is used as an undefined or n/a value.
                       //   For fast sorting.
                       //   (Naively kind of in "reverse order".)
    //Pop * coopPos;     // The position in coopOrd of an entity.

    Pop pop;           // The number of entities in the simulation.

    Round nrOfRounds;  // How many rounds the simulation will run.
    // Should be moved to Settings.

    // pop = signalers + receivers.
    // receivers - signalers = recSigDiff.
    //   recSigDiff takes precedence over population: 1 will be added to
    // population size iff pop and recSigDiff aren't both odd or even.
    //   signalers = (pop-recSigDiff) / 2.
    //   Meant to be non-negative. A negative value might not be 
    // supported.
    signed int recSigDiff;


    // The number of signal types.
    SignalType nrOfSignalTypes;

    // The number of signaler types.
    SignalerType nrOfSignalerTypes;


    // What the resource the receivers have is worth.
    Cost resource;


    // The high quality signaler.
    SignalerType highQual;

} Evo;



// Each bit in a verbosity vector decides if some particular info should be
// printed when appropriate. See below for what each bit means.
typedef uint32_t EvoSimVerbosityVector;

#define EvoSimVerbosity_printErrors      ( (EvoSimVerbosityVector)1 << 0 )
#define EvoSimVerbosity_printResult      ( (EvoSimVerbosityVector)1 << 1 )
#define EvoSimVerbosity_printSim         ( (EvoSimVerbosityVector)1 << 2 )
#define EvoSimVerbosity_printSeed        ( (EvoSimVerbosityVector)1 << 3 )
#define EvoSimVerbosity_printInfo        ( (EvoSimVerbosityVector)1 << 4 )
#define EvoSimVerbosity_asciiPrintSim    ( (EvoSimVerbosityVector)1 << 5 )
#define EvoSimVerbosity_printTime        ( (EvoSimVerbosityVector)1 << 6 )
#define EvoSimVerbosity_printHighQual    ( (EvoSimVerbosityVector)1 << 7 )
#define EvoSimVerbosity_printNames       ( (EvoSimVerbosityVector)1 << 8 )


// Each bit in a pressure vector decides if some particular evolutionary
// pressure should exist. See below for what each bit means.
typedef uint32_t EvoPress;

#define EvoPress_localSignalers       ( (EvoSimVerbosityVector)1 << 0 )
#define EvoPress_globalSignalers      ( (EvoSimVerbosityVector)1 << 1 )
#define EvoPress_localReceivers       ( (EvoSimVerbosityVector)1 << 2 )
#define EvoPress_globalRecHigh        ( (EvoSimVerbosityVector)1 << 3 )
#define EvoPress_globalRecLow         ( (EvoSimVerbosityVector)1 << 4 )
#define EvoPress_globalRecLowExclMid  ( (EvoSimVerbosityVector)1 << 5 )



// Structure containing settings.
typedef struct Settings_
{
    //Round nrOfRounds;  // How many rounds the simulation should run.

    //Pop pop;           // The number of entities in the simulation.


    // Determines what evolutionary pressures will be invoked.
    EvoPress evoPress;


    // A bit vector where each bit determines if some particular info should
    // be printed. 0 means quiet.
    EvoSimVerbosityVector verbosityVector;


    // The current seed. The default is time(NULL).
    unsigned long int seed;

    // The effort spent to break ties in second cooperation cycle.
    //   0 means no effort. 1 means a bit. 2 a bit more...
    uint8_t coopSignal;

    // A strict upper bound for coop at the start.
    //   Relative value compared to lowest; see offset; the real strict
    // upper bound is this plus the offset.
    //Coop coopMaxAtStart;

    // Print weights every N rounds. Depending on the verbosity.
    uint32_t printPeriod;

    // The number of time steps the simulation should run.
    // Time nrOfSteps;

    // How bound to coop2 coop should be. coopBound*coop[a] >= coop2[a].
    //double coopBound;

    // The probability that entities not gaining the most for a round
    // will change, in the most promising direction.
    double changeProb;

    // The probability that entities send a random signal.
    double randomSignalProb;

    // How much the cooperation contribution from the responder
    // should matter to a coop2 proposer's gain.
    //   Set to 0 if you want to turn this off and keep some sort of
    // dictator game.
    //double respContri;


    // The material returns. 1 is the default and means linear returns.
    // 0 means diminishing or logarithmic returns.
    //   0 means log. 1 means linear. 2 means square root. 3 means cube
    // root...
    uint32_t returns;


    // How to print weights. 0 means no printing. 1 means memory dump.
    // 2 means memory dump with entity types separated.
    // 3 means that consecutive entities with the same weights are skipped.
    // 4 means the same as 3 but with weights very close to 0 or 1 rounded.
    uint8_t weightPresentation;


    // The weights will start out with this span. >= 1.
    Qual startSpan;


} Settings;



// The main structure containing everything.
typedef struct EvoSimInstance_
{
    Evo * evo;

    Settings * settings;

} EvoSimInstance;


// Returns a new EvoSimInstance instance.
EvoSimInstance * sigSim_newInstance(void);


// Allocates evolution simulation arrays.
//   Returns true iff there wasn't enough memory.
bool sigSim_allocArrays( EvoSimInstance * esi );


// Returns an appropriate population size.
Pop sigSim_appropriatePop( EvoSimInstance * esi );


// Simulates signal evolution.
//   Returns true iff there wasn't enough memory.
bool sigSim_sim( EvoSimInstance * esi );


#endif // sigSim_H
