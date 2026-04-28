/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     |
    \\  /    A nd           | www.openfoam.com
     \\/     M anipulation  |
-------------------------------------------------------------------------------
    Copyright (C) 2026
-------------------------------------------------------------------------------
License
    This file is part of OpenFOAM.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.

Class
    Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile

Description
    sixDoFRigidBodyMotionRestraints model used to export six-DoF motion data
    directly from OpenFOAM. This restraint does not apply any additional force
    or moment to the body.

SourceFiles
    SixDofOutFile.C

\*---------------------------------------------------------------------------*/

#ifndef SixDofOutFile_H
#define SixDofOutFile_H

#include "sixDoFRigidBodyMotionRestraint.H"
#include "OFstream.H"
#include "Switch.H"
#include "autoPtr.H"
#include "fileName.H"

namespace Foam
{
namespace sixDoFRigidBodyMotionRestraints
{

class SixDofOutFile
:
    public sixDoFRigidBodyMotionRestraint
{
    // Private data

        //- Output file for position and rotation history
        fileName motionFileName_;

        //- Output file for translational and angular velocity history
        fileName velocityFileName_;

        //- Output file format: dat or csv
        word outputFormat_;

        //- Write Euler angles in degrees when true, otherwise radians
        Switch outputDegrees_;

        //- Avoid duplicate writes during outer iterations
        mutable label lastWriteTimeIndex_;

        //- Lazily initialized output stream for motion history
        mutable autoPtr<OFstream> motionFilePtr_;

        //- Lazily initialized output stream for velocity history
        mutable autoPtr<OFstream> velocityFilePtr_;

        //- Open output streams and write file headers
        void initializeOutputFiles() const;

        //- Return the canonical output format name
        word canonicalOutputFormat() const;

        //- Default output file names for the selected format
        fileName defaultMotionFileName() const;
        fileName defaultVelocityFileName() const;

        //- Check whether the given file name is one of the built-in defaults
        static bool isDefaultMotionFileName(const fileName& name);
        static bool isDefaultVelocityFileName(const fileName& name);


public:

    //- Runtime type information
    TypeName("SixDofOutFile");


    // Constructors

        //- Construct from components
        SixDofOutFile
        (
            const word& name,
            const dictionary& sDoFRBMRDict
        );

        //- Construct and return a clone
        virtual autoPtr<sixDoFRigidBodyMotionRestraint> clone() const
        {
            return autoPtr<sixDoFRigidBodyMotionRestraint>
            (
                new SixDofOutFile(*this)
            );
        }


    //- Destructor
    virtual ~SixDofOutFile();


    // Member Functions

        //- Calculate the restraint position, force and moment.
        //  Global reference frame vectors.
        virtual void restrain
        (
            const sixDoFRigidBodyMotion& motion,
            vector& restraintPosition,
            vector& restraintForce,
            vector& restraintMoment
        ) const;

        //- Update properties from given dictionary
        virtual bool read(const dictionary& sDoFRBMRCoeff);

        //- Write
        virtual void write(Ostream&) const;
};

} // End namespace sixDoFRigidBodyMotionRestraints
} // End namespace Foam

#endif

// ************************************************************************* //
