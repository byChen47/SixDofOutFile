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
\*---------------------------------------------------------------------------*/

#include "SixDofOutFile.H"
#include "Pstream.H"
#include "addToRunTimeSelectionTable.H"
#include "mathematicalConstants.H"
#include "quaternion.H"
#include "sixDoFRigidBodyMotion.H"

namespace Foam
{
namespace sixDoFRigidBodyMotionRestraints
{
    defineTypeNameAndDebug(SixDofOutFile, 0);

    addToRunTimeSelectionTable
    (
        sixDoFRigidBodyMotionRestraint,
        SixDofOutFile,
        dictionary
    );
}
}


Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::SixDofOutFile
(
    const word& name,
    const dictionary& sDoFRBMRDict
)
:
    sixDoFRigidBodyMotionRestraint(name, sDoFRBMRDict),
    motionFileName_("BodyMotion.dat"),
    velocityFileName_("BodyVelocity.dat"),
    outputFormat_("dat"),
    outputDegrees_(true),
    lastWriteTimeIndex_(-1),
    motionFilePtr_(),
    velocityFilePtr_()
{
    read(sDoFRBMRDict);

    Info<< "Create SixDofOutFile restraint for six-DoF motion export."
        << endl;
}


Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::~SixDofOutFile()
{}


Foam::word Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::canonicalOutputFormat()
const
{
    if
    (
        outputFormat_ == "csv"
     || outputFormat_ == "CSV"
     || outputFormat_ == "cvs"
     || outputFormat_ == "CVS"
    )
    {
        return "csv";
    }

    return "dat";
}


Foam::fileName
Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::defaultMotionFileName() const
{
    if (canonicalOutputFormat() == "csv")
    {
        return "BodyMotion.csv";
    }

    return "BodyMotion.dat";
}


Foam::fileName
Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::defaultVelocityFileName() const
{
    if (canonicalOutputFormat() == "csv")
    {
        return "BodyVelocity.csv";
    }

    return "BodyVelocity.dat";
}


bool Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::isDefaultMotionFileName
(
    const fileName& name
)
{
    return name == "BodyMotion.dat" || name == "BodyMotion.csv";
}


bool Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::isDefaultVelocityFileName
(
    const fileName& name
)
{
    return name == "BodyVelocity.dat" || name == "BodyVelocity.csv";
}


void Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::initializeOutputFiles()
const
{
    if (!Pstream::master() || (motionFilePtr_.valid() && velocityFilePtr_.valid()))
    {
        return;
    }

    motionFilePtr_.reset(new OFstream(motionFileName_));
    velocityFilePtr_.reset(new OFstream(velocityFileName_));

    if (canonicalOutputFormat() == "csv")
    {
        *motionFilePtr_
            << "Time,X,Y,Z,Surge,Sway,Heave,Roll,Pitch,Yaw" << nl;

        *velocityFilePtr_
            << "Time,Ux,Uy,Uz,OmegaX,OmegaY,OmegaZ" << nl;
    }
    else
    {
        *motionFilePtr_
            << "# Time X Y Z Surge Sway Heave Roll Pitch Yaw" << nl;

        *velocityFilePtr_
            << "# Time Ux Uy Uz OmegaX OmegaY OmegaZ" << nl;
    }
}


void Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::restrain
(
    const sixDoFRigidBodyMotion& motion,
    vector& restraintPosition,
    vector& restraintForce,
    vector& restraintMoment
) const
{
    restraintPosition = motion.centreOfRotation();
    restraintForce = Zero;
    restraintMoment = Zero;

    if (!Pstream::master())
    {
        return;
    }

    const label timeIndex = motion.time().timeIndex();

    if (timeIndex == lastWriteTimeIndex_)
    {
        return;
    }

    initializeOutputFiles();
    lastWriteTimeIndex_ = timeIndex;

    const scalar t = motion.time().value();
    const point centreOfMass = motion.centreOfMass();
    const vector displacement = centreOfMass - motion.initialCentreOfMass();
    vector rotationAngle
    (
        quaternion(motion.orientation()).eulerAngles(quaternion::XYZ)
    );

    if (outputDegrees_)
    {
        rotationAngle *= 180.0/constant::mathematical::pi;
    }

    const vector v = motion.v();
    const vector omega = motion.omega();

    if (canonicalOutputFormat() == "csv")
    {
        *motionFilePtr_
            << t << ','
            << centreOfMass.x() << ','
            << centreOfMass.y() << ','
            << centreOfMass.z() << ','
            << displacement.x() << ','
            << displacement.y() << ','
            << displacement.z() << ','
            << rotationAngle.x() << ','
            << rotationAngle.y() << ','
            << rotationAngle.z() << nl;

        *velocityFilePtr_
            << t << ','
            << v.x() << ','
            << v.y() << ','
            << v.z() << ','
            << omega.x() << ','
            << omega.y() << ','
            << omega.z() << nl;
    }
    else
    {
        *motionFilePtr_
            << t << ' '
            << centreOfMass.x() << ' '
            << centreOfMass.y() << ' '
            << centreOfMass.z() << ' '
            << displacement.x() << ' '
            << displacement.y() << ' '
            << displacement.z() << ' '
            << rotationAngle.x() << ' '
            << rotationAngle.y() << ' '
            << rotationAngle.z() << nl;

        *velocityFilePtr_
            << t << ' '
            << v.x() << ' '
            << v.y() << ' '
            << v.z() << ' '
            << omega.x() << ' '
            << omega.y() << ' '
            << omega.z() << nl;
    }

    if (motion.report())
    {
        Info<< "SixDofOutFile write at t = " << t
            << ", displacement = " << displacement
            << ", rotation = " << rotationAngle
            << endl;
    }
}


bool Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::read
(
    const dictionary& sDoFRBMRDict
)
{
    sixDoFRigidBodyMotionRestraint::read(sDoFRBMRDict);

    const bool motionFileSpecified =
        sDoFRBMRCoeffs_.readIfPresent("motionFile", motionFileName_);
    const bool velocityFileSpecified =
        sDoFRBMRCoeffs_.readIfPresent("velocityFile", velocityFileName_);

    sDoFRBMRCoeffs_.readIfPresent("outputFormat", outputFormat_);
    sDoFRBMRCoeffs_.readIfPresent("outputDegrees", outputDegrees_);

    outputFormat_ = canonicalOutputFormat();

    if (!motionFileSpecified && isDefaultMotionFileName(motionFileName_))
    {
        motionFileName_ = defaultMotionFileName();
    }

    if (!velocityFileSpecified && isDefaultVelocityFileName(velocityFileName_))
    {
        velocityFileName_ = defaultVelocityFileName();
    }

    motionFilePtr_.clear();
    velocityFilePtr_.clear();
    lastWriteTimeIndex_ = -1;

    return true;
}


void Foam::sixDoFRigidBodyMotionRestraints::SixDofOutFile::write
(
    Ostream& os
) const
{
    os.writeEntry("motionFile", motionFileName_);
    os.writeEntry("velocityFile", velocityFileName_);
    os.writeEntry("outputFormat", outputFormat_);
    os.writeEntry("outputDegrees", outputDegrees_);
}


// ************************************************************************* //
